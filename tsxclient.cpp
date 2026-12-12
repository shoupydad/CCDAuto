#include "tsxclient.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/un.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
//#include "cdefs.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

tsxClient::tsxClient()
{

}

/*
 * connect to a server using the given hostname and port name or number (in
 * host byte order)
 *     or
 * connect to a local-domain rendezvous point path
 */

bool tsxClient::connectToTSX() {

    struct sockaddr_in outserver;
    unsigned long ipaddr;
    struct hostent *hp;
    char buffer[200];

#ifdef KEEPALIVE
    int on = 1;
#endif

    /* clear the server structure */

    bzero((char *)&outserver, sizeof(outserver));

    /* if the host "name" is an IP address, use it */

    if (strspn(TSX_SERVER_IP, "0123456789.") == strlen(TSX_SERVER_IP)) {

      /* convert the address to numeric */

        if ((ipaddr = inet_addr(TSX_SERVER_IP)) == (unsigned long)-1) {
        sprintf(buffer, "*** Warning - malformed TSXServer IP address %s\n", TSX_SERVER_IP);
        mainWindow->StatusPrint(buffer);
        return false;
      }

      /* and save it in the server structure */

      bcopy((char *)&ipaddr, (char *)&outserver.sin_addr.s_addr, sizeof(ipaddr));

    } else {

        /* otherwise, look up the server host name */

        if ((hp = gethostbyname(TSX_SERVER_IP)) == (struct hostent *)NULL) {
            sprintf(buffer, "*** Warning - Can't get host IP by name:  %s\n", hstrerror(h_errno));
            mainWindow->StatusPrint(buffer);
        return false;
      }

  /* and save the host IP address in the server structure */

      bcopy((char *)hp->h_addr, (char *)&outserver.sin_addr.s_addr,
                                  hp->h_length);
    }

  /* save the host port number in the server structure */

    outserver.sin_port = htons((u_short)TSX_PORT);

  /* mark this as an Internet address */

    outserver.sin_family = AF_INET;

  /* create a socket to talk to the server */

    if ((outputSocket = socket(PF_INET, SOCK_STREAM, 0)) < 0) {
      mainWindow->StatusPrint("*** Warning - failed to create outbound socket (connectToTSX)\n");
      return false;
    }

  /* connect to the server's well-known socket */

    if (connect(outputSocket, (struct sockaddr *)&outserver, sizeof(outserver)) < 0) {
        mainWindow->StatusPrint("*** Warning - connect failed (connectToTSX)\n");
      return false;
    }

  #ifdef KEEPALIVE
  /* turn on keepalive for the connection */
    if (setsockopt(output_sock, SOL_SOCKET, SO_KEEPALIVE,
                           (char *)&on,sizeof(on)) < 0) {
      (void)logmsg("cnx", errno, "set keepalive failed");

      (void)close(output_sock);
      return -1;
    }
  #endif

    return true;
}


bool tsxClient::disconnectFromTSX() {

//    close(outputSocket);
    return false;
}


bool tsxClient::doTransaction(char *ScriptFileName, char *Response) {

    char *newbuff;
    struct iovecs veclist;
    size_t buflen = 0;
    ssize_t writelen;
    int save_errno;
    FILE *fptr;
    char buffer[200];
    char buff[4096];

    // start with an empty I/O vector list

    veclist.iov = (struct iovec *)NULL;
    veclist.niovecs = 0;
    veclist.totlen = 0;

    // Open script file

    fptr = fopen(ScriptFileName, "r");
    if (fptr == nullptr) {
        sprintf(buffer, "*** Warning - Can't open TSX script file: %s (doTransaction)\n", ScriptFileName);
        mainWindow->StatusPrint(buffer);
        return false;
    }

    // copy records from the input to the output

    while (fgets(buff, sizeof(buff), fptr) != (char *)NULL) {

      // accumulate the (possibly modified) records for a single big write(2)

      buflen += accumulate_iovectors(cmdbuff, CMDBUFF_SIZE, buflen, veclist);
    }

  /* the loop should terminate via input script file EOF */

  /* save the error number in case an error occurred */
    save_errno = -errno;

  /* handle file input failure */
    if (ferror(in)) {
      (void)fputs("script read failed\n", stderr);
      return save_errno;
    }

  /* a user error (such as in commenting) might cause an empty script file */
    if (buflen == 0) {
      (void)fputs("script file is empty\n", stderr);
      return -EIO;
    }

  /* if we're supposed to echo the script, do so */
    if (echo_flag) {
      /* write the modified script to standard output in one go */
      writelen = write(STDOUT_FILENO, cmdbuff, buflen);

      /* just ignore echo failures for now */
    }

  /* if we're supposed to send the script, do so */
    if (send_flag) {
      /* write the modified script to the script server in one go */
      writelen = write(out, cmdbuff, buflen);

      /* check for output failure */
      if (writelen < 0) {
        save_errno = -errno;
        (void)fputs("write to script server failed\n", stderr);
        return save_errno;
      }

      /* handle a short write (we should really do something more clever here,
       * such as attempting to write the remaining data) */
      if (writelen < veclist.totlen) {
        /* short write */
        (void)fprintf(stderr, "short write (%ld of %ld) to script server\n",
                                writelen, veclist.totlen);
        return -EIO;
      }
    }
    else
      /* not sending; fake a successful write */
      writelen = 0;

  /* for lack of anything better, return the total write length */
    return writelen;
  }



  /* copy a socket to a C file descriptor (we expect exactly one record) */

  static int copy_sock_to_file(int in, FILE *out)

  {
    ssize_t readlen;
    int save_errno;

  /* if we didn't actually send the script, don't bother waiting for a response */
    unless (send_flag)
      return 0;

  /* mark the response as upcoming in case we echoed the script */
    (void)puts("Response:");

  /* read the response */
    readlen = read(in, buff, BUFSIZ - 1);

  /* handle error */
    if (readlen < 0) {
      save_errno = -errno;

      (void)fputs("read from script server failed\n", stderr);

      return save_errno;
    }

  /* handle EOF */
    if (readlen == 0) {
      (void)fputs("EOF from script server\n", stderr);
      return 0;
    }

  /* otherwise, nul-terminate the response and emit it */
    buff[readlen] = '\0';

    (void)printf("%s\n", buff);
    (void)fflush(stdout);

  /* return the response length */
    return (int)readlen;



    return false;
}

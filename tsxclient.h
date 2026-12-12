#ifndef TSXCLIENT_H
#define TSXCLIENT_H

#include <QObject>

#define TSX_SERVER_IP "127.0.0.1"
#define TSX_PORT 3040

/* structure to return a list of I/O vectors */
struct iovecs {
  struct iovec *iov;
  int niovecs;
  size_t totlen;
};

/* buffer to write modified script in one big write(2) */
#define CMDBUFF_SIZE   4096

/* where to find the server */
#define TSXHOST_ENV   "TSXHOST"
#define TSXPORT_ENV   "TSXPORT"

#define DEFAULT_TSXHOST   "localhost"
#define DEFAULT_TSXPORT   "3040"

class tsxClient
{
public:
    tsxClient();

    bool connectToTSX();
    bool doTransaction(char *ScriptFileName, char *Response);
    bool disconnectFromTSX();

private:
    int outputSocket;
    char cmdbuff[CMDBUFF_SIZE + 1];
    bool suppress_comments;
    bool in_comment;
};

#endif // TSXCLIENT_H



#ifndef ASTROCALCS_H
#define ASTROCALCS_H

/* -----------------------------------------------------------                */
/* -         Protocol header for telescope control algoriths -                */
/* -----------------------------------------------------------                */
/*                                                                            */
/* Copyright 2008 John Kielkopf                                               */
/* kielkopf@louisville.edu                                                    */
/*                                                                            */
/* Distributed under the terms of the General Public License (see LICENSE)    */
/*                                                                            */
/* Date: July 2, 2012                                                         */
/* Version: 1.4                                                               */
/*                                                                            */
/* History:                                                                   */
/*                                                                            */
/* September 7, 2006                                                          */
/*   Version 1.0                                                              */
/*   Created algorithms header from nexstar protocol header                   */
/*                                                                            */
/* December 26, 2011                                                          */
/*   Version 1.3                                                              */
/*   Updated version of algorithms.c                                          */
/*                                                                            */
/* July 1, 2014                                                               */
/*   Version 1.4                                                              */
/*   Leapsecond increment                                                     */
/*                                                                            */



/* The difference between terrestrial and ephemeris time is determined */
/*   by the accumulated number of leapseconds at this moment.          */

#ifndef LEAPSECONDS
#define LEAPSECONDS    35.0
#endif

/* Important physical constants */

#ifndef PI
#define PI             3.14159265358
#endif


class AstroCalcs {

public:
    AstroCalcs();

    /* Test algorithms */

    void TestAlgorithms(void);

    /* Calculation utilities */

    double Map24(double hour);
    double Map12(double hour);
    double Map360(double angle);
    double Map180(double angle);
    double frac(double x);

    /* Date and time */

    double CalcJD(int ny, int nm, int nd, double ut);
    double JDNow(void);
    double CalcLST(int year, int month, int day, double ut, double glong);
    double LSTNow(void);
    double UTNow(void);

    /* Precession, nutation and stellar aberration at any epoch FK5 coordinates */

    void PrecessToEOD(double epoch, double *ra, double *dec);
    void PrecessToEpoch(double epoch, double *ra, double *dec);
    void ProperMotion(double epoch, double *ra, double *dec,
      double pm_ra, double pm_dec);

    /* J2000 to and from EOD */

    void Precession(double *ra, double *dec, int dirflag);
    void Apparent(double *ra, double *dec, int dirflag);

    /* EOD corrections */

    void Nutation(double *ra, double *dec, int dirflag);
    void Aberration(double *ra, double *dec, int dirflag);

    /* Coordinate transformations */

    void EquatorialToHorizontal(double ha, double dec, double *az, double *alt);
    void HorizontalToEquatorial(double az, double alt, double *ha, double *dec);
    void CelestialToEcliptical(double ra, double dec, double *lambda, double *beta);
    void EclipticalToCelestial(double lambda, double beta, double *ra, double *dec);

    /* Earth and its orbit */

    double TrueObliquity(void);
    double MeanObliquity(void);
    double NObliquity(void);
    double NLongitude(void);
    double LongitudeSun(void);
    double Eccentricity(void);
    double LongitudePerihelion(void);
};

#endif // ASTROCALCS_H

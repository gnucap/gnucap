/*$Id: u_opt.h,v 26.127 2009/11/09 16:06:11 al Exp $ -*- C++ -*-
 * Copyright (C) 2001 Albert Davis
 * Author: Albert Davis <aldavis@gnu.org>
 *
 * This file is part of "Gnucap", the Gnu Circuit Analysis Package
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 *------------------------------------------------------------------
 * all the options set by the .options card.
 */
//testing=script,complete 2006.07.14
#ifndef U_OPT_H
#define U_OPT_H
#include "mode.h"
/*--------------------------------------------------------------------------*/
class CS;
class CARD;
class NODE;
class LANGUAGE;
class CARD_LIST;
class NODE;
/*--------------------------------------------------------------------------*/
/* integration method selector -- not all methods are implemented */
enum method_t {meUNKNOWN=0,	// no method set
	       meEULER,		// backware Euler, unless forced to other
	       meEULERONLY,	// backward Euler only
	       meTRAP,		// usually trap, but euler where better
	       meTRAPONLY,	// always trapezoid
	       meGEAR2,		// usually gear2, but euler where better
	       meGEAR2ONLY,	// always gear2 (except breakpoints)
	       meTRAPGEAR,	// alt trap & gear2
	       meTRAPEULER,	// alt trap & euler
	       meNUM_METHODS};	// number of methods (array dimension)
/*--------------------------------------------------------------------------*/
inline int compare_(method_t a, method_t b)
{
  if(a<b){
    return -1;
  }else if(a>b){
    return 1;
  }else{
    return 0;
  }
}
/*--------------------------------------------------------------------------*/
inline OMSTREAM& operator<<(OMSTREAM& o, method_t t) {
  const std::string s[] = {"unknown", "euler", "euleronly", "trap", "traponly",
		     "gear2", "gear2only", "trapgear", "trapeuler"};
  return (o << s[t]);
}
/*--------------------------------------------------------------------------*/
struct order_t : public std::string {
  order_t(const char*s) : std::string(s) {}
  order_t& operator=(std::string& s) {
    std::string::operator=(s);
    return *this;
  }
  order_t& operator=(char const*s) { untested();
    std::string::operator=(s);
    return *this;
  }
  CS& parse(CS& cmd);
};
/*--------------------------------------------------------------------------*/
enum phase_t {pDEGREES, pRADIANS, pP_DEGREES, pN_DEGREES};
inline OMSTREAM& operator<<(OMSTREAM& o, phase_t t) {
  const std::string s[] = {"degrees", "radians", "+degrees", "-degrees"};
  return (o << s[t]);
}
/*--------------------------------------------------------------------------*/
enum UNITS {uSI, uSPICE};
inline OMSTREAM& operator<<(OMSTREAM& o, UNITS t) {
  const std::string s[] = {"si", "spice"};
  return (o << s[t]);
}
/*--------------------------------------------------------------------------*/
enum {dsINIT=001, dsRANGE=002, dsDEVLIMIT=004, dsDEVREGION=010, dsREVERSE=020};
/*--------------------------------------------------------------------------*/
class INTERFACE OPT {
private:
  explicit OPT(const OPT&) {unreachable(); incomplete();}
public:
  explicit OPT() {}
  ~OPT() {}
  void command(CS& cmd, CARD_LIST* Scope);
private:
  bool set_values(CS& cmd, CARD_LIST* Scope);
  void print(OMSTREAM& where);
public:
  enum ITL {DCBIAS=1, DCXFER=2, TRLOW=3, TRHIGH=4, TRTOTAL=5, SSTEP=6,
	WCASE=7, TRACE=8, ITL_COUNT=9};
  enum {_keep_time_steps = 5};
public:
  static bool acct;	    // flag: print accounting info
  static bool listing;	    // flag: print listing
  static bool mod;	    // flag: print models
  static bool page;	    // flag: do page ejects
  static bool node;	    // flag: print node table
  static bool opts;	    // flag: print options
  static double gmin;	    // minimum conductance allowed
  static double bypasstol;  // bypass tolerance multiplier
  static double loadtol;    // trace load tolerance multiplier
  static double reltol;	    // relative error tolerance
  static double abstol;	    // absolute current error tolerance
  static double vntol;	    // absolute voltage error tolerance
  static double trtol;	    // transient error overestimation factor
  static double chgtol;	    // charge tolerance
  static double pivtol;	    // minimum acceptable pivot
  static double pivrel;	    // max to min ratio in a column?
  static int numdgt;	    // number of digits to display
  static double tnom_c;	    // nominal temperature
  static int cptime;	    // max allowed cpu time (seconds)
  static int limtim;	    // amt of time to reserve for plots
  static int limpts;	    // max points to print
  static int lvlcod;	    // enum: if == 2, solve fast
  static int lvltim;	    // enum: how to control time step
  static method_t method;   // enum: integration method
  static int maxord;	    // max order of integration
  static double defl;	    // MOS default channel length
  static double defw;	    // MOS default channel width
  static double defad;	    // MOS default drain diffusion area
  static double defas;	    // MOS default source diffusion area
  static double scale;	    // Scale factor, ngspice 11.1.5
  
  static bool clobber;	    // allow to overwrite files without question
  static bool keys_between_nodes; // allow keywords between nodes
  static double floor;	    // display as zero if less than this
  static double vfloor;	    // display voltages as zero if less than this  
  static double dampmax;    // Newton-Raphson damping coefficient max
  static double dampmin;    // Newton-Raphson damping coefficient min
  static int dampstrategy;  // bit flags, damping strategy options
  static double roundofftol;// rel tolerance for zeroing after subtraction
  static int32_t rndseed;   // random seed
  static double temp_k;     // ambient temperature
  static double shortckt;   // short resistance
  static int picky;	    // error picky-ness
  static unsigned outwidth; // width of output devices
  static double ydivisions; // plot divisions, y axis
  static phase_t phase;	    // how to print phase (degrees or radians)
  static order_t order;     // ordering method
  static smode_t mode;	    // mixed-mode mode preference
  static NODE const* default_logic; // VAMS LRM Section 3.8, "default discipline"
  static CARD const* connect_rules;
  // static cmode_t connect_mode; // VAMS LRM 7.7.4
  static int transits;	    // number of good transitions for digital
  static bool dupcheck;	    // check for duplicates on read
  static bool traceadv;     // advance only elements that need it
  static bool bypass;	    // bypass model evaluation, if appropriate
  static bool incmode;	    // make incremental changes to the matrix
  static bool lcbypass;	    // bypass L and C evaluation when appropriate
  static bool lubypass;	    // bypass parts of LU decomposition, if appropriate
  static bool fbbypass;	    // bypass fwd & back sub when last iter converged
  static bool traceload;    // load only elements that need it, using queue
  static double predictor;  // use explicit predictor
  static int itermin;	    // forced min iteration count.
  static double vmax;	    // + voltage limit for nonlinear calculations
  static double vmin;	    // - voltage limit for nonlinear calculations
  static double dtmin;	    // smallest internal step in transient analysis
  static double dtratio;    // ratio of max / min dt in transient analysis
  static double time_unit;  // time_unit from IEEE1364
  static bool rstray;	    // include stray resistors in models
  static bool cstray;	    // include stray capacitors in models
  static int harmonics;	    // number of harmonics in fourier analysis
  static double trstepgrow; // limit of step size growth in transient analysis
  static double trstephold; // hold step size growth, converges slowly
  static double trstepshrink;// amt to shrink step size on convergence failure
  static double trreject;   // how bad trunc error has to be to reject a step
  static int trsteporder;   // interpolation order for step size control
  static double trstepcoef[_keep_time_steps]; // coefficient for step size control
  static bool showall;	    // flag: show development flags
  static int foooo;	    // a reusable value to aid development
  static int diodeflags;    // convergence heuristic flags for diode
  static int mosflags;      // convergence heuristic flags for mosfet
  static bool quitconvfail; // quit on convergence failure
  static bool edit;	    // use readline - command editing
  static int recursion;	    // max recursion depth
  static LANGUAGE* language; // simulation language
  static bool case_insensitive;
  static UNITS units;
  
  static double lowlim;	    // 1 - reltol
  static double uplim;	    // 1 + reltol
  
  static int itl[ITL_COUNT];// 1=dc (bias) iteration limit
			    // 2=dc transfer iteration limit
			    // 3=lower transient iteration limit
			    // 4=upper transient iteration limit
			    // 5=transient total iterations allowed
			    // 6=source stepping iteration limit
			    // 7=worst case iteration limit
			    // 8=trace nonconvergence start iteration
};
/*--------------------------------------------------------------------------*/
class SET_RUN_MODE {
private:
  RUN_MODE _old_run_mode;
  explicit SET_RUN_MODE() :_old_run_mode(ENV::run_mode) {unreachable();}
public:
  explicit SET_RUN_MODE(RUN_MODE rm)
    :_old_run_mode(ENV::run_mode) 
  {
    ENV::run_mode = rm;
  }
  ~SET_RUN_MODE()
  {
    ENV::run_mode = _old_run_mode;
  }
};
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
#endif
// vim:ts=8:sw=2:noet:

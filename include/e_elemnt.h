/*$Id: e_elemnt.h 2016/09/11 04:58:04 al Exp $ -*- C++ -*-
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
 * base class for simple elements
 */
//testing=script 2006.07.12
#ifndef E_ELEMNT_H
#define E_ELEMNT_H
#include "m_cpoly.h"
#include "m_matrix.h"
#include "m_divdiff.h"
#include "l_denoise.h"
#include "e_compon.h"
#include "e_node.h"
/*--------------------------------------------------------------------------*/
class INTERFACE ELEMENT : public COMPONENT {
protected:
  mutable node_t _nodes[NODES_PER_BRANCH]; // nodes (0,1:out, 2,3:in)
public:
  CPOLY1   _m0;		// matrix parameters, new
  CPOLY1   _m1;		// matrix parameters, 1 fill ago
  double   _loss0{0.};	// shunt conductance
  double   _loss1{0.};
  COMPLEX  _acg{0.};	// ac admittance matrix values
public: // commons
  COMPLEX  _ev{0.};	// ac effective value (usually real)
  double   _dt{0.};

  double   _time[OPT::_keep_time_steps];
  FPOLY1   _y1;		// iteration parameters, 1 iter ago
  FPOLY1   _y[OPT::_keep_time_steps]; /* charge or flux, and deriv.	*/
private:
  double _value{0.};    // value, still needed in modelgen commons.
protected:
  explicit ELEMENT(COMMON_COMPONENT* c=nullptr);
  explicit ELEMENT(const ELEMENT& p);
  ~ELEMENT() {}
  
  void	   store_values()		{assert(_y[0]==_y[0]); _y1=_y[0];}
  //void   reject_values()		{ untested(); _y0 = _y1;}
  void expand_first()override;
public:
  void	set_value(double v);
  void	set_value(const std::string& v);
  void	set_value(double v, COMMON_COMPONENT* c);
  double value()const;

  bool	   skip_dev_type(CS&);
private: // obsolete -- do not use in new code
  void     obsolete_set_value(double v) final override{
    if(!has_common()){
    }else if(common()->has_value()){itested();
    }else{
    }
    set_value(v);
  }
public: // override virtual
  bool	   print_type_in_spice()const override {return false;}
  void	   ac_begin() override;
  void	   tr_begin() override;
  void	   tr_restore() override;
  void	   dc_advance() override;
  void	   tr_advance() override;
  void	   tr_advance_recursive() override;
  void	   tr_regress() override;
  bool	   tr_needs_eval()const override {/*assert(!is_q_for_eval());*/ return !is_constant();}
#if 0
  void	   tr_queue_eval()	{ untested();
    if(tr_needs_eval()) { untested();
      q_eval();
    }else{ untested();
    }
  }
#endif
  TIME_PAIR tr_review() override;

  //void   map_nodes();
  void	   tr_iwant_matrix() override = 0;
  void	   ac_iwant_matrix() override = 0;
  double   tr_probe_num(const std::string&)const override;
  XPROBE   ac_probe_ext(const std::string&)const override;

protected: // inline, below
  double   dampdiff(double*, const double&);

  void	   tr_load_inode();
  void	   tr_unload_inode();
  void	   ac_load_inode();

  void	   tr_load_shunt(node_t& no1, node_t& no2, double* new_value, double* old_value);
  void	   tr_load_shunt()	{tr_load_shunt(n_(OUT1), n_(OUT2), &_loss0, &_loss1);}
  void	   tr_unload_shunt();
  void	   ac_load_shunt(node_t& no1, node_t& no2, COMPLEX new_value);
  void	   ac_load_shunt()	{ac_load_shunt(n_(OUT1), n_(OUT2), _loss0);}

  void	   tr_load_source(node_t& no1, node_t& no2, double* value, double* old_value);
  void	   tr_load_source()	{tr_load_source(n_(OUT1), n_(OUT2), &_m0.c0, &_m1.c0);}
  void	   tr_unload_source();
  void	   ac_load_source();

  void	   tr_load_couple();
  void	   tr_unload_couple();
  void	   ac_load_couple();

  void	   tr_load_passive()	{tr_load_shunt(n_(OUT1), n_(OUT2), &_m0.c1, &_m1.c1);
				 tr_load_source(n_(OUT1), n_(OUT2),&_m0.c0, &_m1.c0);}
  void	   tr_unload_passive();
  void	   ac_load_passive();

  void	   tr_load_active();
  void	   tr_unload_active();
  void	   ac_load_active();

  // don't use. misleading name
  void	   tr_load_extended(const node_t& no1, const node_t& no2,
			    const node_t& ni1, const node_t& ni2,
			    double* value, double* old_value) {itested();
    return tr_load_asymmetric(no1, no2, ni1, ni2, value, old_value);
  }
  // don't use. misleading name
  void	   ac_load_extended(const node_t& no1, const node_t& no2,
			    const node_t& ni1, const node_t& ni2,
			    COMPLEX value) { itested();
    return ac_load_asymmetric(no1, no2, ni1, ni2, value);
  }

  void	   tr_load_asymmetric(const node_t& no1, const node_t& no2,
			    const node_t& ni1, const node_t& ni2,
			    double* value, double* old_value);
  void	   ac_load_asymmetric(const node_t& no1, const node_t& no2,
			    const node_t& ni1, const node_t& ni2,
			    COMPLEX value);

  void	   tr_load_source_point(node_t& no1, double* value, double* old_value);
  void	   ac_load_source_point(node_t& no1, COMPLEX new_value);

  void	   tr_load_diagonal_point(const node_t& no1, double* value, double* old_value);
  void	   ac_load_diagonal_point(const node_t& no1, COMPLEX value);
  
  void	   tr_load_point(const node_t& no1, const node_t& no2,
			 double* value, double* old_value);
  void	   ac_load_point(const node_t& no1, const node_t& no2,
			 COMPLEX value);
  
  bool	   conv_check()const;
  bool	   has_tr_eval()const;
  bool	   has_ac_eval()const;
  bool	   using_tr_eval()const;
  bool	   using_ac_eval()const;
  void	   tr_eval();
  void	   ac_eval();

protected: // in .cc
  void	   tr_iwant_matrix_passive(node_t& no1, node_t& no2);
  void	   tr_iwant_matrix_passive()	{tr_iwant_matrix_passive(n_(OUT1), n_(OUT2));}
  void	   tr_iwant_matrix_control();
  void	   tr_iwant_matrix_all();
  void	   tr_iwant_matrix_inode();
  void	   tr_iwant_matrix_shunt()	{tr_iwant_matrix_passive();}
  void	   tr_iwant_matrix_extended()	{tr_iwant_matrix_all();}
  void	   tr_iwant_matrix_active(){
    assert(matrix_nodes() == 4);
    assert(is_device());
    assert(!subckt());
    tr_iwant_matrix_control();
  }

  void	   ac_iwant_matrix_passive();
  void	   ac_iwant_matrix_control();
  void	   ac_iwant_matrix_all();
  void	   ac_iwant_matrix_inode();
  void	   ac_iwant_matrix_shunt()	{ac_iwant_matrix_passive();}
  void	   ac_iwant_matrix_extended()	{ac_iwant_matrix_all();}
  void	   ac_iwant_matrix_active()     {ac_iwant_matrix_control();}

public:
  template<class iter>
  double   tr_review_trunc_error(iter q, double const* first=nullptr) const;
  bool     tr_review_check(double& timestep)const;

  double   tr_outvolts()const	{return dn_diff(_sim->v0(n_(OUT1)),
                                                _sim->v0(n_(OUT2)));}
  double   tr_outvolts_limited()const{return volts_limited(n_(OUT1),n_(OUT2));}
  COMPLEX  ac_outvolts()const	{return n_(OUT1)->vac() - n_(OUT2)->vac();}

  virtual  double  tr_involts()const		= 0;
  virtual  double  tr_input()const		{return tr_involts();}
  virtual  double  tr_involts_limited()const	= 0;
  virtual  double  tr_input_limited()const	{return tr_involts_limited();}
  virtual  double  tr_amps()const;
  virtual  COMPLEX ac_involts()const		= 0;
  virtual  COMPLEX ac_amps()const;

  virtual int order()const		{return OPT::trsteporder;}
  virtual double error_factor()const	{return OPT::trstepcoef[OPT::trsteporder];}
protected:
  int param_count()const override {
    if(!has_common()) {
      return 1 + COMPONENT::param_count();
    }else{
      return COMPONENT::param_count();
    }
  }
  int  set_param_by_name(std::string, std::string)override;
  void set_param_by_index(int, std::string&, int)override;
public:
  node_t& n_(int i)const override{
    assert(_nodes); assert(i>=0); assert(i<NODES_PER_BRANCH); return _nodes[i];
  }
};
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
inline double ELEMENT::dampdiff(double* v0, const double& v1)
{
  //double diff = v0 - v1;
  assert(v0);
  assert(*v0 == *v0);
  assert(v1 == v1);
  double diff = dn_diff(*v0, v1);
  assert(diff == diff);
  if (!_sim->is_advance_or_first_iteration()) {
    diff *= _sim->_damp;
    *v0 = v1 + diff;
  }else{
  }
  return mfactor() * ((_sim->is_inc_mode()) ? diff : *v0);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_inode()
{
  double d = dampdiff(&_loss0, _loss1);
  if (d != 0.) {
    _sim->_aa.load_couple(n_(OUT1).m_(), n_(IN1).m_(), -d);
    _sim->_aa.load_couple(n_(OUT2).m_(), n_(IN1).m_(),  d);
  }else{
  }
  _loss1 = _loss0;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_unload_inode()
{untested();
  _loss0 = 0.;
  _sim->mark_inc_mode_bad();
  tr_load_inode();
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_inode()
{
  _sim->_acx.load_couple(n_(OUT1).m_(), n_(IN1).m_(), -mfactor() * _loss0);
  _sim->_acx.load_couple(n_(OUT2).m_(), n_(IN1).m_(),  mfactor() * _loss0);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_shunt(node_t& no1, node_t& no2,
				     double* new_value, double* old_value)
{
  double d = dampdiff(new_value, *old_value);
  if (d != 0.) {
    _sim->_aa.load_symmetric(no1.m_(), no2.m_(), d);
  }else{
  }
  *old_value = *new_value;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_unload_shunt()
{itested();
  _loss0 = 0.;
  _sim->mark_inc_mode_bad();
  tr_load_shunt();
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_shunt(node_t& no1, node_t& no2, COMPLEX new_value)
{
  _sim->_acx.load_symmetric(no1.m_(), no2.m_(), mfactor() * new_value);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_source(node_t& no1, node_t& no2,
				    double* new_value, double* old_value)
{
  double d = dampdiff(new_value, *old_value);
  if (d != 0.) {
    if (no2.m_() != 0) {
      _sim->i(no2) += d;
    }else{
    }
    if (no1.m_() != 0) {
      _sim->i(no1) -= d;
    }else{
    }
  }else{
  }
  *old_value = *new_value;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_unload_source()
{
  _m0.c0 = _m0.c1 = 0.;
  _sim->mark_inc_mode_bad();
  tr_load_source();
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_source()
{
  if (n_(OUT2).m_() != 0) {
    n_(OUT2)->iac() += mfactor() * _acg;
  }else{
  }
  if (n_(OUT1).m_() != 0) {
    n_(OUT1)->iac() -= mfactor() * _acg;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_couple()
{
  double d = dampdiff(&_m0.c1, _m1.c1);
  if (d != 0.) {
    _sim->_aa.load_couple(n_(OUT1).m_(), n_(OUT2).m_(), d);
  }else{
  }
  _m1.c1 = _m0.c1;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_unload_couple()
{untested();
  _m0.c0 = _m0.c1 = 0.;
  _sim->mark_inc_mode_bad();
  tr_load_couple(); // includes _m1 = _m0
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_couple()
{
  _sim->_acx.load_couple(n_(OUT1).m_(), n_(OUT2).m_(), mfactor() * _acg);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_unload_passive()
{
  _m0.c0 = _m0.c1 = 0.;
  _sim->mark_inc_mode_bad();
  tr_load_passive(); // includes _m1 = _m0
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_passive()
{
  _sim->_acx.load_symmetric(n_(OUT1).m_(), n_(OUT2).m_(), mfactor() * _acg);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_active()
{
  double d = dampdiff(&_m0.c1, _m1.c1);
  if (d != 0.) {
    _sim->_aa.load_asymmetric(n_(OUT1).m_(), n_(OUT2).m_(),
		       n_(IN1).m_(), n_(IN2).m_(), d);
  }else{
  }
  _m1.c1 = _m0.c1;
  tr_load_source(); // includes _m1 = _m0
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_unload_active()
{untested();
  _m0.c0 = _m0.c1 = 0.;
  _sim->mark_inc_mode_bad();
  tr_load_active(); // includes _m1 = _m0
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_active()
{
  _sim->_acx.load_asymmetric(n_(OUT1).m_(), n_(OUT2).m_(),
		      n_(IN1).m_(), n_(IN2).m_(), mfactor() * _acg);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_asymmetric(const node_t& no1, const node_t& no2,
				      const node_t& ni1, const node_t& ni2,
				      double* new_value, double* old_value)
{
  double d = dampdiff(new_value, *old_value);
  if (d != 0.) {
    _sim->_aa.load_asymmetric(no1.m_(), no2.m_(), ni1.m_(), ni2.m_(), d);
  }else{
  }
  *old_value = *new_value;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_asymmetric(const node_t& no1, const node_t& no2,
				      const node_t& ni1, const node_t& ni2,
				      COMPLEX new_value)
{
  _sim->_acx.load_asymmetric(no1.m_(), no2.m_(), ni1.m_(), ni2.m_(), mfactor() * new_value);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_source_point(node_t& no1,
				   double* new_value, double* old_value)
{
  double d = dampdiff(new_value, *old_value);
  if (d != 0.) {
    if (no1.m_() != 0) {
      _sim->i(no1) += d;
    }else{itested();
    }
  }else{
  }
  *old_value = *new_value;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_source_point(node_t& no1, COMPLEX new_value)
{itested();
  if (no1.m_() != 0) {itested();
    no1->iac() += mfactor() * new_value;
  }else{itested();
  }
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_diagonal_point(const node_t& no1,
					    double* new_value, double* old_value)
{
  double d = dampdiff(new_value, *old_value);
  if (d != 0.) {
    _sim->_aa.load_diagonal_point(no1.m_(), d);
  }else{
  }
  *old_value = *new_value;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_diagonal_point(const node_t& no1, COMPLEX new_value)
{
  _sim->_acx.load_diagonal_point(no1.m_(), mfactor() * new_value);
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_load_point(const node_t& no1, const node_t& no2,
				   double* new_value, double* old_value)
{itested();
  double d = dampdiff(new_value, *old_value);
  if (d != 0.) {itested();
    _sim->_aa.load_point(no1.m_(), no2.m_(), d);
  }else{itested();
  }
  *old_value = *new_value;
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_load_point(const node_t& no1, const node_t& no2,
				   COMPLEX new_value)
{itested();
  _sim->_acx.load_point(no1.m_(), no2.m_(), mfactor() * new_value);
}
/*--------------------------------------------------------------------------*/
inline bool ELEMENT::conv_check()const
{
  return conchk(_y1.f1, _y[0].f1)
    && conchk(_y1.f0, _y[0].f0)
    && conchk(_y1.x,  _y[0].x, OPT::vntol);
}
/*--------------------------------------------------------------------------*/
inline bool ELEMENT::has_tr_eval()const
{
  return (has_common() && common()->has_tr_eval());
}
/*--------------------------------------------------------------------------*/
inline bool ELEMENT::has_ac_eval()const
{
  return (has_common() && common()->has_ac_eval());
}
/*--------------------------------------------------------------------------*/
inline bool ELEMENT::using_tr_eval()const
{
  return (has_probes() || has_tr_eval());
}
/*--------------------------------------------------------------------------*/
inline bool ELEMENT::using_ac_eval()const
{
  return (has_probes() || has_ac_eval());
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::tr_eval()
{
  if (has_tr_eval()) {
    common()->tr_eval(this);
  }else{
    // can get here if a simple device has probes
    // ( or in value sweeps? )
    _y[0].f1 = value();
    _y[0].f0 = _y[0].x * _y[0].f1;
  }
  set_converged(conv_check());
}
/*--------------------------------------------------------------------------*/
inline void ELEMENT::ac_eval()
{
  if (has_ac_eval()) {
    common()->ac_eval(this);
  }else{
    // can get here if a simple device has probes
    _ev = _y[0].f1;
  }
}
/*--------------------------------------------------------------------------*/
namespace{
template<class iter>
double getf0(iter f){return f->f0;}
}
/*--------------------------------------------------------------------------*/
template<class iter>
double ELEMENT::tr_review_trunc_error(iter q, double const* first) const
{
  struct invf_ {
    double operator()(int i)const {
      assert(i>3);
      double ret = 1./24.;
      for(int j = 5; j<=i; ++j){ untested();
	ret /= j;
      }
      return ret;
    }
  } invf;
  double timestep;
  if (_time[0] <= 0.) {
    // DC, I know nothing
    timestep = NEVER;
  }else{
    int error_deriv; // which derivative to use for error estimate
    if (order() >= OPT::_keep_time_steps - 2) {
      error_deriv = OPT::_keep_time_steps - 1;
    }else if (order() < 0) {untested();
      error_deriv = 1;
    }else{
      error_deriv = order()+1;
    }
    for (int i=error_deriv; i>0; --i) {
      if (_time[i-1] <= _time[i]) {
	// not enough info to use that derivative, use a lower order derivative
	error_deriv = i-1;
      }else{
      }
    }
    assert(error_deriv > 0);
    assert(error_deriv < OPT::_keep_time_steps);
    for (int i=error_deriv; i>0; --i) {
      assert(_time[i] < _time[i-1]);
    }

    double c[OPT::_keep_time_steps];
    iter a = q;
    if(first){
      *c = *first;
    }else{
    }
    for (int i=!!first; i<error_deriv+1; ++i) {
      // assert(a!=e);
      c[i] = getf0(a++);
    }
    divided_differences(c, error_deriv+1, _time);
    // now c[i]*i! is i'th derivative

    assert(OPT::_keep_time_steps >= 5);
    trace4(("ts " + long_label()).c_str(), error_deriv, error_factor(),
	   OPT::trsteporder, OPT::trstepcoef[OPT::trsteporder] );
    trace5("time", _time[0], _time[1], _time[2], _time[3], _time[4]);
//    trace5("ddiff", c[0], c[1], c[2], c[3], c[4]);

    if (c[error_deriv] == 0) {
      // avoid divide by zero
      timestep = NEVER;
    }else{
      assert(error_deriv);
      a = q;
      double m;
      if(first){
	m = std::abs(*first);
      }else{
	m = std::abs(getf0(a++));
      }
      m = std::max(m, std::abs(getf0(a)));
      double chargetol = std::max(OPT::chgtol, OPT::reltol * m);
      double tol = OPT::trtol * chargetol;
      double denom = error_factor() * std::abs(c[error_deriv]);
      assert(tol > 0.);
      assert(denom > 0.);
      switch (error_deriv) { // pow is slow.
      case 1:  timestep = tol / denom; break;
      case 2:  timestep = sqrt(tol / denom * .5); break;
      case 3:  timestep = cbrt(tol / denom * (1./6.)); break;
      default: timestep = pow((tol / denom * invf(error_deriv)), 1./(error_deriv)); break;
      }
      trace4("", chargetol, tol, denom, timestep);
    }
  }
  assert(timestep > 0.);
  return timestep;
}
/*--------------------------------------------------------------------------*/
#endif
// vim:ts=8:sw=2:noet:

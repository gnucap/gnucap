/*$Id: u_sim_data.h  $ -*- C++ -*-
 * Copyright (C) 2009 Albert Davis
 *               2024-2026 Felix Salfelder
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
 * simulation data
 */
//testing=obsolete
#ifndef U_SIM_DATA_H
#define U_SIM_DATA_H
#include "constant.h"
#include "l_compar.h"
#include "u_event.h"
#include "u_opt.h"
#include "u_node.h"
#include "m_matrix_solver.h"
#include "c_comand.h"
/*--------------------------------------------------------------------------*/
// external
class WAVE;
class CARD;
class CARD_LIST;
class LOGIC_NODE;
class CKT_BASE;
/*--------------------------------------------------------------------------*/
enum TRI_STATE {tsNO=0, tsYES=1, tsBAD=-1};
/*--------------------------------------------------------------------------*/
class INTERFACE SIM_DATA : public CMD {
public:
  double _time0{0.};	/* time now */
  double _freq{0.};	/* AC frequency to analyze at (Hertz) */
  double _damp{0.};	/* Newton-Raphson damping coefficient actual */
  double _dtmin{0.};	/* min internal step size */
  bool _bypass_ok{true};/* flag: ok to bypass model evaluation */
  bool _fulldamp{false};/* flag: big iter. jump. use full (min) damp */
  double _last_time{0.};/* time at which "volts" is valid */
  bool _freezetime{false};/* flag: don't advance stored time */
  int _iter[iCOUNT];
  int _user_nodes{0};
  int _subckt_nodes{0};
  int _model_nodes{0};
  mutable std::vector<node_t> _nodes;
  COMPLEX _jomega{0.,0,};/* AC frequency to analyze at (radians) */
  bool _limiting{true};	/* flag: node limiting */
  double _vmax{0};
  double _vmin{0};
  bool _uic{false};	/* flag: use initial conditions (spice-like) */
  TRI_STATE _inc_mode{tsNO};	/* flag: make incremental changes (3 state) */
  SIM_MODE _mode{s_NONE};	/* simulation type (AC, DC, ...) */
  SIM_PHASE _phase{p_NONE};	/* phase of simulation (iter, init-dc,) */
  int	*_nm{nullptr};	/* node map (external to internal)	*/
  double *_i{nullptr};	/* dc-tran current (i) vector		*/
  double *_v0{nullptr};	/* dc-tran voltage, new			*/
  double *_vt1{nullptr};/* dc-tran voltage, 1 time ago		*/
			/*  used to restore after rejected step	*/
  COMPLEX *_ac{nullptr};/* ac right side			*/
  COMPLEX *_noise{nullptr};/* noise vector			*/
private:
  bool _nstat{false};	/* indicate status, use _vdc?		*/
public:
  double *_vdc{nullptr};/* saved dc voltages			*/
  static BSMATRIX<double> _aa;	/* raw matrix for DC & tran */
  static BSMATRIX<double>& _lu;/* alias used in modelgen models */
  static BSMATRIX<COMPLEX> _acx;/* raw & decomposed matrix for AC */
  EVENT_QUEUE _eq;
  std::deque<CARD*> _explast_q;
  std::deque<CARD*> _loadq;
  std::deque<CARD*> _acceptq;
  std::deque<CARD*>  _evalq1; /* evaluate queues -- alternate between */
  std::deque<CARD*>  _evalq2; /* build one while other is processed */
  std::deque<CARD*>  _late_evalq; /* eval after everything else */
  std::deque<CARD*>* _evalq{nullptr};/* pointer to evalq to process */
  std::deque<CARD*>* _evalq_uc{nullptr};/* pointer to evalq under construction */
  WAVE *_waves{nullptr};      /* storage for waveforms "store" command*/
  SIM_MODE _has_op;
  SIM_DATA();
  explicit SIM_DATA(SIM_DATA const&);
  ~SIM_DATA();
private:
  node_t& n_(int i)const override {assert(i<matrix_nodes()); return _nodes[i];}
  int new_node();
  void do_it(CS&, CARD_LIST*)override {unreachable();}
  void expand_last()override;
public:
  int matrix_nodes()const {return int(_nodes.size());}
  bool is_first_expand() {return !_nstat;}
  void alloc_hold_vectors(CARD_LIST* scope); /* s__init.cc */
  void alloc_vectors();
  void unalloc_vectors();
  void init(CARD_LIST* scope);
  void uninit();
  void set_limit();  /* s__aux.cc */
  void set_limit(double v);
  void clear_limit();
  void keep_voltages();
  void restore_voltages();
  void zero_voltages();
  void map__nodes(CARD_LIST* scope);		/* s__map.cc */
  int init_node_count(int user, int sub, int mod);
  int newnode_user()   {++_user_nodes;   return new_node();}
  int newnode_subckt() {++_subckt_nodes; return new_node();}
  int newnode_model()  {++_model_nodes;  return new_node();}
  bool is_inc_mode()	 {return _inc_mode;}
  bool inc_mode_is_no()	 {return _inc_mode == tsNO;}
  bool inc_mode_is_bad() {return _inc_mode == tsBAD;}
  void set_inc_mode_bad() {_inc_mode = tsBAD;}
  void set_inc_mode_yes() {_inc_mode = tsYES;}
  void set_inc_mode_no()  {_inc_mode = tsNO;}
  void mark_inc_mode_bad() {
    switch (_inc_mode) {
    case tsYES: _inc_mode = tsBAD; break;
    case tsBAD: break;
    case tsNO:  break;
    }
  }
  double new_event(double Time, CARD* Owner=nullptr) {
    assert(Time <= BIGBIG);
    double time;
    if (_dtmin <= 0.) {
      // DC,OP analysis.
      time = Time;
    }else if (Time <= _time0+_dtmin) {
      time = std::ceil(Time/_dtmin) * _dtmin;
    }else{
      time = std::round(Time/_dtmin) * _dtmin;
    }
    _eq.push(time, Owner);
    return time;
  }
  void set_command_none() {_mode = s_NONE;}
  void set_command_ac()	  {_mode = s_AC;}
  void set_command_dc()	  {_mode = s_DC;}
  void set_command_op()	  {_mode = s_OP;}
  void set_command_tran() {_mode = s_TRAN;}
  void set_command_fourier() {_mode = s_FOURIER;}
  SIM_MODE sim_mode()	   {return _mode;}
  bool command_is_ac()	   {return _mode == s_AC;}
  bool command_is_dc()	   {return _mode == s_DC;}
  bool command_is_op()	   {return _mode == s_OP;}
  //bool command_is_tran()    {return _mode == s_TRAN;}
  //bool command_is_fourier() {return _mode == s_FOURIER;}
  bool analysis_is_ac()      {return _mode == s_AC;}
  bool analysis_is_dcop()    {return _mode == s_DC || _mode == s_OP;}
  bool analysis_is_static()  {return _phase == p_INIT_DC || _phase == p_DC_SWEEP;}
  bool analysis_is_restore() {return _phase == p_RESTORE;}
  bool analysis_is_tran()    {return _mode == s_TRAN || _mode == s_FOURIER;}
  bool analysis_is_tran_static()  {return analysis_is_tran() && _phase == p_INIT_DC;}
  bool analysis_is_tran_restore() {return analysis_is_tran() && _phase == p_RESTORE;}
  bool analysis_is_tran_dynamic() {return analysis_is_tran() && _phase == p_TRAN;}

  void reset_iteration_counter(int i) {assert(up_order(0,i,iCOUNT-1)); _iter[i] = 0;}
  void count_iterations(int i)	{assert(up_order(0,i,iCOUNT-1)); ++_iter[i];}
  int iteration_tag()const      {return _iter[iTOTAL];}
  int iteration_number()const   {return _iter[iSTEP];}
  bool is_initial_step()	{return (_iter[_mode] <= 1  && analysis_is_static());}
  bool is_advance_iteration()const   {return (_iter[iSTEP] == 0);}
  bool is_advance_or_first_iteration()const {assert(_iter[iSTEP]>=0); return (_iter[iSTEP]<=1);}
  bool is_first_iteration()const     {assert(_iter[iSTEP] > 0); return (_iter[iSTEP] == 1);}
  bool is_second_iteration()const    {assert(_iter[iSTEP] > 0); return (_iter[iSTEP] == 2);}
  bool is_iteration_number(int n)const    {return (_iter[iSTEP] == n);}
  bool exceeds_iteration_limit(OPT::ITL itlnum)const {return(_iter[iSTEP] > OPT::itl[itlnum]);}
  bool uic_now() {return _uic && analysis_is_static() && _time0==0.;}
  SIM_MODE has_op()const {return _has_op;}
public: // inline node xs
  double v0(node_t const&)const;
  COMPLEX vac(node_t const&)const;
  double& i(node_t& n);
  // COMPLEX&    iac(node_t& n);
};
/*--------------------------------------------------------------------------*/
inline double SIM_DATA::v0(node_t const& n) const
{
  assert(n.m_() >= 0);
  assert(n.m_() <= matrix_nodes());
//  assert(!n.m_() || n.n_() || n.root().n_()); root is private.
//  assert(!n.m_() || n.n_()->m_() == n.m_()); NODE is e_
  //    //assert(n_()->v0() == NODE::_sim->_v0[m_()]);
  return _v0[n.m_()];
}
/*--------------------------------------------------------------------------*/
inline COMPLEX SIM_DATA::vac(node_t const& n) const
{
  assert(n.m_() >= 0);
  assert(n.m_() <= matrix_nodes());
  assert(n.n_());
  //assert(n_()->m_() == m_());
  //assert(n_()->vac() == NODE::_ac[m_()]);
  return _ac[n.m_()];
}
/*--------------------------------------------------------------------------*/
inline double& SIM_DATA::i(node_t& n)
{
  assert(n.m_() >= 0);
  assert(n.m_() <= matrix_nodes());
  return _i[n.m_()];
}
/*--------------------------------------------------------------------------*/
#if 0
  COMPLEX&    iac() {untested();
    assert(n_());
    assert(n_()->m_() == m_());
    assert(n_()->iac() == NODE::_ac[m_()]);
    //return n_()->iac();
    return NODE::_sim->_ac[m_()];
  }
#endif
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
#endif
// vim:ts=8:sw=2:noet:

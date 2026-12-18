/*$Id: d_logic.cc  $ -*- C++ -*-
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
 * logic model and device.
 * netlist syntax:
 * device:  mxxxx  out gnd vdd in1 in2 ... family gatetype
 * model:   .model mname LOGIC <args>
 */
//testing=script,sparse 2023.11.22
#include "globals.h"
#include "u_xprobe.h"
#include "u_nodemap.h"
#include "e_logicmod.h"
#include "e_subckt.h"
#include "e_logic.h"
#include "e_elemnt.h"
#include "e_hsparam.h"
#include "e_logicnode__.cc"
/*--------------------------------------------------------------------------*/
namespace {
/*--------------------------------------------------------------------------*/
class DEV_LOGIC : public ELEMENT {
  double* _delay{nullptr};
public:
  enum {OUTNODE=0,BEGIN_IN=1}; //node labels
  enum {PORTS_PER_GATE = 10};
private:
  int		_lastchangenode{0};
  int		_quality{qGOOD};
  std::string	_failuremode{"ok"};
  smode_t	_oldgatemode{moUNKNOWN};
  smode_t	_gatemode{moUNKNOWN};
  static int	_count;
  mutable node_l _nodes[PORTS_PER_GATE];	/* PORTS_PER_GATE <= PORTSPERSUBCKT */
public:
  explicit	DEV_LOGIC(COMMON_COMPONENT* c=nullptr);
  explicit	DEV_LOGIC(const DEV_LOGIC& p);
		~DEV_LOGIC()		{--_count;}
private: // override virtuals
  char	   id_letter()const override	{return 'U';}
  std::string value_name()const override{ untested();return "";}
  bool	      print_type_in_spice()const override{return true;}
  std::string dev_type()const override{assert(has_common()); return common()->name();}
  int	   tail_size()const override {return 2;}
  int	   max_nodes()const override {return PORTS_PER_GATE;}
  int	   min_nodes()const override {return BEGIN_IN+1;}
  int	   matrix_nodes()const override	{ untested();return 2;}
  int	   net_nodes()const override {return _net_nodes;}
  CARD*	   clone()const override {return new DEV_LOGIC(*this);}
  void	   precalc_first()override {ELEMENT::precalc_first(); if (subckt()) {subckt()->precalc_first();}}
  void	   expand_first()override;
  void	   expand()override;
  void	   precalc_last() override;
  //void   map_nodes();

  void	   tr_iwant_matrix()override;
  void	   tr_begin()override;
  void	   tr_restore()override;
  void	   dc_advance()override;
  void	   tr_advance()override;
  void	   tr_regress()override;
  bool	   tr_needs_eval()const override;
  void	   tr_queue_eval()override;
  bool	   do_tr()override;
  void	   tr_load()override;
  void	   tr_unload()override;
  TIME_PAIR tr_review()override;
  void	   tr_accept()override;
  void	   accept(SIM_PHASE);
  double   tr_involts()const override	{ untested();unreachable(); return 0;}
  //double tr_input()const		//ELEMENT
  double   tr_involts_limited()const override { untested();unreachable(); return 0;}
  //double tr_input_limited()const	//ELEMENT
  //double tr_amps()const		//ELEMENT
  double   tr_probe_num(const std::string&)const override;

  void	   ac_iwant_matrix()override;
  void	   ac_begin()override;
  void	   do_ac()override	{untested();  assert(subckt());  subckt()->do_ac();}
  void	   ac_load()override	{untested();  assert(subckt());  subckt()->ac_load();}
  COMPLEX  ac_involts()const override	{ untested();unreachable(); return 0.;}
  COMPLEX  ac_amps()const override	{ untested();unreachable(); return 0.;}
  XPROBE   ac_probe_ext(const std::string&)const override;

  node_l& n_(int i)const override {
    assert(_nodes); assert(i>=0); assert(i<PORTS_PER_GATE); return _nodes[i];
  }
  std::string port_name(int i)const override {
    assert(i >= 0);
    assert(i < PORTS_PER_GATE);
    const COMMON_LOGIC* c = dynamic_cast<const COMMON_LOGIC*>(common());
    assert(c);
    return c->port_name(i);
    //static std::string names[PORTS_PER_GATE] = {"out",
    //    "in1", "in2", "in3", "in4", "in5", "in6", "in7", "in8", "in9"};
    //return names[i];
  }
public:
  static int count()			{untested();return _count;}
private:
  bool	   tr_eval_digital();
  bool	   want_analog()const;
  bool	   want_digital()const;
public:
  void set_parameters(const std::string& Label, CARD* Parent,
		      COMMON_COMPONENT* Common, double Value,
		      int state_count, double state[],
		      int node_count, const node_t nodes[])override;
};
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::set_parameters(const std::string& Label, CARD *Owner,
			       COMMON_COMPONENT *Common, double Value,
			       int num_states, double States[],
			       int node_count, const node_t Nodes[])
{itested();
  set_label(Label);
  set_owner(Owner);
  if(Value==0.){itested();
  }else if(Common){ untested();
    Common = Common->clone();
    Common->set_param_by_name("delay", to_string(Value));
  }else{ untested();
    incomplete();
  }
  attach_common(Common);

  assert(node_count <= max_nodes());
  _net_nodes = short(node_count);
  if(node_count){itested();
    std::copy_n(Nodes, node_count, (node_t*)&n_(0));
  }else{itested();
  }
  if(num_states == 1){itested();
    _delay = States;
  }else{itested();
  }
}
/*--------------------------------------------------------------------------*/
class LOGIC_AND : public COMMON_LOGIC {
private:
  explicit LOGIC_AND(const LOGIC_AND& p) :COMMON_LOGIC(p){++_count;}
  COMMON_COMPONENT* clone()const override{return new LOGIC_AND(*this);}
public:
  explicit LOGIC_AND(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l* n,  int incount)const override {
    LOGICVAL out(n[0]->lv());
    for (int ii=1; ii<incount; ++ii) {
      out &= n[ii]->lv();
    }
    return out;
  }
  std::string name()const override	  {return "and";}
};
/*--------------------------------------------------------------------------*/
class LOGIC_NAND : public COMMON_LOGIC {
private:
  explicit LOGIC_NAND(const LOGIC_NAND&p):COMMON_LOGIC(p){++_count;}
  COMMON_COMPONENT* clone()const override {return new LOGIC_NAND(*this);}
public:
  explicit LOGIC_NAND(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l* n, int incount)const override {
    LOGICVAL out(n[0]->lv());
    for (int ii=1; ii<incount; ++ii) {
      out &= n[ii]->lv();
    }
    return ~out;
  }
  std::string name()const override	  {return "nand";}
};
/*--------------------------------------------------------------------------*/
class LOGIC_OR : public COMMON_LOGIC {
private:
  explicit LOGIC_OR(const LOGIC_OR& p)	 :COMMON_LOGIC(p){itested();++_count;}
  COMMON_COMPONENT* clone()const override {itested(); return new LOGIC_OR(*this);}
public:
  explicit LOGIC_OR(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l* n, int incount)const override{
    LOGICVAL out(n[0]->lv());
    for (int ii=1; ii<incount; ++ii) {
      out |= n[ii]->lv();
    }
    return out;
  }
  std::string name()const override	  {itested();return "or";}
};
/*--------------------------------------------------------------------------*/
class LOGIC_NOR : public COMMON_LOGIC {
private:
  explicit LOGIC_NOR(const LOGIC_NOR& p) :COMMON_LOGIC(p) {++_count;}
  COMMON_COMPONENT* clone()const override {return new LOGIC_NOR(*this);}
public:
  explicit LOGIC_NOR(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l* n, int incount)const override {
    LOGICVAL out(n[0]->lv());
    for (int ii=1; ii<incount; ++ii) {
      out |= n[ii]->lv();
    }
    return ~out;
  }
  std::string name()const override	  {return "nor";}
};
/*--------------------------------------------------------------------------*/
class LOGIC_XOR : public COMMON_LOGIC {
private:
  explicit LOGIC_XOR(const LOGIC_XOR& p) :COMMON_LOGIC(p){itested();++_count;}
  COMMON_COMPONENT* clone()const override {itested(); return new LOGIC_XOR(*this);}
public:
  explicit LOGIC_XOR(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l* n, int incount)const override {untested();
    LOGICVAL out(n[0]->lv());
    for (int ii=1; ii<incount; ++ii) {untested();
      out ^= n[ii]->lv();
    }
    return out;
  }
  std::string name()const override	  {itested();return "xor";}
};
/*--------------------------------------------------------------------------*/
class LOGIC_XNOR : public COMMON_LOGIC {
private:
  explicit LOGIC_XNOR(const LOGIC_XNOR&p):COMMON_LOGIC(p){itested();++_count;}
  COMMON_COMPONENT* clone()const override {itested(); return new LOGIC_XNOR(*this);}
public:
  explicit LOGIC_XNOR(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l* n, int incount)const override {untested();
    LOGICVAL out(n[0]->lv());
    for (int ii=1; ii<incount; ++ii) {untested();
      out ^= n[ii]->lv();
    }
    return ~out;
  }
  std::string name()const override	  {itested();return "xnor";}
};
/*--------------------------------------------------------------------------*/
class LOGIC_INV : public COMMON_LOGIC {
private:
  explicit LOGIC_INV(const LOGIC_INV& p) :COMMON_LOGIC(p){++_count;}
  COMMON_COMPONENT* clone()const override {return new LOGIC_INV(*this);}
public:
  explicit LOGIC_INV(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l* n, int)const override {
    return ~n[0]->lv();
  }
  std::string name()const override	  {return "inv";}
};
/*--------------------------------------------------------------------------*/
class LOGIC_NONE : public COMMON_LOGIC {
private:
  explicit LOGIC_NONE(const LOGIC_NONE&p):COMMON_LOGIC(p){untested();++_count;}
  COMMON_COMPONENT* clone()const override {untested(); return new LOGIC_NONE(*this);}
public:
  explicit LOGIC_NONE(int c=0)		  :COMMON_LOGIC(c) {}
  LOGICVAL logic_eval(const node_l*, int)const override {untested();
    return lvXX;
  }
  std::string name()const override	  {untested();return "error";}
};
/*--------------------------------------------------------------------------*/
DEV_LOGIC::DEV_LOGIC(COMMON_COMPONENT* c) : ELEMENT(c)
{
  ++_count;
}
/*--------------------------------------------------------------------------*/
DEV_LOGIC::DEV_LOGIC(const DEV_LOGIC& p) : ELEMENT(p)
{
  assert(max_nodes() == PORTS_PER_GATE);
  for (int ii = 0;  ii < max_nodes();  ++ii) {
    _nodes[ii] = p._nodes[ii];
  }
  ++_count;
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::precalc_last()
{
  ELEMENT::precalc_last();
  // duplicate in e_subckt.
  if (subckt()) {
    if(HS_PARAM const* h = hsparam()){
      h->precalc_hierarchy(scope()->params(), subckt()->params());
    }else{ untested();
    }
    subckt()->precalc_last();
  }else{
  }
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::expand_first()
{
  ELEMENT::expand_first();
  attach_model();

  const COMMON_LOGIC* c = prechecked_cast<const COMMON_LOGIC*>(common());
  assert(c);

  const MODEL_LOGIC* m = dynamic_cast<const MODEL_LOGIC*>(c->model());
  if (!m) {
    throw Exception_Model_Type_Mismatch(long_label(), c->modelname(), "logic family (LOGIC)");
  }else{
  }

  std::string subckt_name(c->modelname()+c->name()+to_string(net_nodes()-BEGIN_IN));
  try {
    const CARD* model = find_looking_out(subckt_name);
    
    if(auto ms = dynamic_cast<const MODEL_SUBCKT*>(model)) {
      auto s = prechecked_cast<const BASE_SUBCKT*>(ms->component_proto());
      assert(s);
      _gatemode = OPT::mode;
      renew_subckt(s, nullptr/*&(c->_params)*/);
    }else if(auto sss = dynamic_cast<const BASE_SUBCKT*>(model)) { untested();
      // reachable from spice
      _gatemode = OPT::mode;
      renew_subckt(sss, nullptr/*&(c->_params)*/);
    }else{ untested();
      error(((!_sim->is_first_expand()) ? (bDEBUG) : (bWARNING)),
	    long_label() + ": " + subckt_name + " is not a subckt, forcing digital\n");
    }
  }catch (Exception_Cant_Find&) {
    error(((!_sim->is_first_expand()) ? (bDEBUG) : (bWARNING)), 
	  long_label() + ": can't find subckt: " + subckt_name + ", forcing digital\n");
  }

  static NODE* hybrid = node_dispatcher["hybrid"];
  NODE const* logic = hybrid;
  if(!subckt()) {
    logic = OPT::default_logic;
  }else{
  }

  assert(logic);
  n_(0).set_type(logic);
  n_(0).set_output();
  for (int ii = 1;  ii < net_nodes();  ++ii) {
    _nodes[ii].set_type(logic);
    _nodes[ii].set_input();
  }
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::expand()
{
  ELEMENT::expand();
  if(subckt()){
    subckt()->expand_();
  }else{
  }
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::tr_iwant_matrix()
{
  if (subckt()) {
    subckt()->tr_iwant_matrix();
  }else{
  }
  ////////tr_iwant_matrix_passive();
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::tr_begin()
{
  ELEMENT::tr_begin();
  n_(OUTNODE)->tr_begin();
  if (!subckt()) {
    _gatemode = moDIGITAL;
    n_(OUTNODE)->set_mode(_gatemode);
    _oldgatemode = _gatemode;
  }else{
    _gatemode = (OPT::mode==moMIXED) ? moANALOG : OPT::mode;
    n_(OUTNODE)->set_mode(_gatemode);
    _oldgatemode = _gatemode;
    subckt()->tr_begin();
  }
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::tr_restore()
{
  ELEMENT::tr_restore();
  if (!subckt()) {
    _gatemode = moDIGITAL;
  }else{untested();
    _gatemode = (OPT::mode==moMIXED) ? moANALOG : OPT::mode;
    subckt()->tr_restore();
  }
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::dc_advance()
{
  ELEMENT::dc_advance();

  if (_gatemode != _oldgatemode) {untested();
    tr_unload();
    n_(OUTNODE)->set_mode(_gatemode);
    _oldgatemode = _gatemode;
  }else{
  }
  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:   unreachable(); break;
  case moANALOG:
    assert(subckt());
    subckt()->dc_advance();
    break;
  case moDIGITAL:
    if (n_(OUTNODE)->in_transit()) {
      //q_eval(); evalq is not used for DC
      n_(OUTNODE)->propagate();
    }else{
    }
    break;
  }
  q_accept();
}
/*--------------------------------------------------------------------------*/
/* tr_advance: the first to run on a new time step.
 * It sets up preconditions for the new time.
 */
void DEV_LOGIC::tr_advance()
{
  ELEMENT::tr_advance();

  if (_gatemode != _oldgatemode) {
    tr_unload();
    n_(OUTNODE)->set_mode(_gatemode);
    _oldgatemode = _gatemode;
  }else{
  }
  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:   unreachable(); break;
  case moANALOG:
    assert(subckt());
    subckt()->tr_advance();
    break;
  case moDIGITAL: 
    if (n_(OUTNODE)->in_transit()) {
      q_eval();
      if (_sim->_time0 >= n_(OUTNODE)->final_time()) {
	n_(OUTNODE)->propagate();
      }else{
	// not ready to propagate.
      }
    }else{
    }
    break;
  }
  q_accept();
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::tr_regress()
{
  ELEMENT::tr_regress();

  if (_gatemode != _oldgatemode) {untested();
    tr_unload();
    n_(OUTNODE)->set_mode(_gatemode);
    _oldgatemode = _gatemode;
  }else{
  }
  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:   unreachable(); break;
  case moANALOG:
    assert(subckt());
    subckt()->tr_regress();
    break;
  case moDIGITAL:
    q_eval();
    if (n_(OUTNODE)->last_change_time() > _sim->_time0) {
      n_(OUTNODE)->unpropagate();
      assert(_sim->_time0 < n_(OUTNODE)->final_time());
    }else if (_sim->_time0 >= n_(OUTNODE)->final_time()) {untested();
      n_(OUTNODE)->propagate();
    }else{
    }
    break;
  }
  q_accept();
}
/*--------------------------------------------------------------------------*/
/* tr_needs_eval
 * in digital mode ... DC always returns true, to queue it.
 * tran always returns false, already queued by tr_advance if needed
 */
bool DEV_LOGIC::tr_needs_eval()const
{
  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:   unreachable(); break;
  case moDIGITAL:
    //assert(!is_q_for_eval());
    if (_sim->analysis_is_restore()) {
    }else if (_sim->analysis_is_static()) {
    }else{
    }
    return (_sim->analysis_is_static() || _sim->analysis_is_restore());
  case moANALOG:untested();
    
    assert(!is_q_for_eval());
    assert(subckt());
    return subckt()->tr_needs_eval();
  }
  unreachable();
  return false;
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::tr_queue_eval()
{
  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:	  unreachable(); break;
  case moDIGITAL: ELEMENT::tr_queue_eval(); break;
  case moANALOG:  assert(subckt()); subckt()->tr_queue_eval(); break;
  }
}
/*--------------------------------------------------------------------------*/
bool DEV_LOGIC::tr_eval_digital()
{
  assert(_gatemode == moDIGITAL);
  if (_sim->analysis_is_restore()) {
  }else if (_sim->analysis_is_static()) {
  }else{
  }
  if (_sim->analysis_is_static() || _sim->analysis_is_restore()) {
    accept(p_INIT_DC);
  }else{
    assert(_sim->analysis_is_tran_dynamic());
  }
  
  const COMMON_LOGIC* c = prechecked_cast<const COMMON_LOGIC*>(common());
  assert(c);
  const MODEL_LOGIC* m = prechecked_cast<const MODEL_LOGIC*>(c->model());
  assert(m);
  if(n_(OUTNODE).m_()!=INVALID_NODE){
    _y[0].x = 0.;
    _y[0].f1 = n_(OUTNODE)->to_analog(m);
    _y[0].f0 = 0.;
    _m0.x = 0.;
    _m0.c1 = 1./m->rs;
    _m0.c0 = _y[0].f1 / m->rs;
    set_converged(conv_check());
    store_values();
    q_load();
  }else if(!_sim->analysis_is_static()) {
    if(converged()){
    }else{ untested();
    }
  }else{
    _y[0].f1 = n_(OUTNODE)->lv();
    set_converged(_y1.f1 == _y[0].f1);
    _y1.f1 = _y[0].f1;
  }
  
  return converged();
}
/*--------------------------------------------------------------------------*/
bool DEV_LOGIC::do_tr()
{  
  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:   unreachable(); break;
  case moDIGITAL: set_converged(tr_eval_digital()); break;
  case moANALOG:  assert(subckt()); set_converged(subckt()->do_tr()); break;
  }
  return converged();
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::tr_load()
{
  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:   unreachable(); break;
  case moDIGITAL:
    tr_load_diagonal_point(n_(OUTNODE), &_m0.c1, &_m1.c1);
    tr_load_source_point(n_(OUTNODE), &_m0.c0, &_m1.c0);
    break;
  case moANALOG:  assert(subckt()); subckt()->tr_load(); break;
  }
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::tr_unload()
{
  if (subckt()) {
    switch (_gatemode) {
    case moUNKNOWN: unreachable(); break;
    case moMIXED:   unreachable(); break;
    case moDIGITAL:		   break;
    case moANALOG:  untested();    break;
    }
    subckt()->tr_unload();
    assert(_m0.c0 == 0.);
    assert(_m0.c1 == 0.);
  }else{untested();
    switch (_gatemode) {
    case moUNKNOWN: unreachable(); break;
    case moMIXED:   unreachable(); break;
    case moDIGITAL: untested(); break;
    case moANALOG:  untested(); break;
    }
    _m0.c0 = _m0.c1 = 0.;
    _sim->mark_inc_mode_bad();
    tr_load();
  }
}
/*--------------------------------------------------------------------------*/
TIME_PAIR DEV_LOGIC::tr_review()
{
  // not calling ELEMENT::tr_review();

  // q_accept(); in advance.
  //digital mode queues events explicitly in tr_accept

  switch (_gatemode) {
  case moUNKNOWN: unreachable(); break;
  case moMIXED:   unreachable(); break;
  case moDIGITAL: _time_by.reset(); break;
  case moANALOG:  assert(subckt()); _time_by = subckt()->tr_review(); break;
  }
  return _time_by;
}
/*--------------------------------------------------------------------------*/
/* tr_accept: This runs after everything has passed "review".
 * It sets up and queues transitions, and sometimes determines logic states.
 */
void DEV_LOGIC::tr_accept()
{
  accept(p_TRAN);
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::accept(SIM_PHASE Ph)
{
  assert(_gatemode == moDIGITAL || _gatemode == moANALOG);
  const COMMON_LOGIC* c = prechecked_cast<const COMMON_LOGIC*>(common());
  assert(c);
  const MODEL_LOGIC* m = prechecked_cast<const MODEL_LOGIC*>(c->model());
  assert(m);
  /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */
  /* Check quality and get node info to local array. */
  /* side effect --- generate digital values for analog nodes */
  assert(PORTS_PER_GATE == max_nodes());
  {
    if(n_(OUTNODE).m_() != INVALID_NODE){
      n_(OUTNODE)->to_logic(m, n_(OUTNODE)->v0());
    }else{
    }
    _quality = n_(OUTNODE)->quality();  /* the worst quality on this device */
    _failuremode = n_(OUTNODE)->failure_mode();    /* what is wrong with it? */
    _lastchangenode = OUTNODE;		/* which node changed most recently */
    int lastchangeiter=n_(OUTNODE)->d_iter();/* iteration # when it changed */
    trace0(long_label().c_str());
    trace2(n_(OUTNODE)->failure_mode().c_str(), OUTNODE, n_(OUTNODE)->quality());
    
    for (int ii = BEGIN_IN;  ii < net_nodes();  ++ii) {
      if(n_(ii).m_()!=INVALID_NODE){
	n_(ii)->to_logic(m, n_(ii)->v0());
      }else{
      }
      if (n_(ii)->quality() < _quality) {
	_quality = n_(ii)->quality();
	_failuremode = n_(ii)->failure_mode();
      }else{
      }
      if (n_(ii)->d_iter() >= lastchangeiter) {
	lastchangeiter = n_(ii)->d_iter();
	_lastchangenode = ii;
      }else{
      }
      trace2(n_(ii)->failure_mode().c_str(), ii, n_(ii)->quality());
    }
    /* If _lastchangenode == OUTNODE, no new changes, bypass may be ok.
     * Otherwise, an input changed.  Need to evaluate.
     * If all quality are good, can evaluate as digital.
     * Otherwise need to evaluate as analog.
     */
    trace3(_failuremode.c_str(), _lastchangenode, lastchangeiter, _quality);
  }
  /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */  
  if (want_analog()) {
    if (_gatemode == moDIGITAL) {untested();
      error(bTRACE, "%s:%u:%g switch to analog, %s\n", long_label().c_str(),
	    _sim->iteration_tag(), _sim->_time0, _failuremode.c_str());
      _oldgatemode = _gatemode;
      _gatemode = moANALOG;
    }else{
    }
    assert(_gatemode == moANALOG);
  }else{
    assert(want_digital());
    if (_gatemode == moANALOG) {
      error(bTRACE, "%s:%u:%g switch to digital\n",
	    long_label().c_str(), _sim->iteration_tag(), _sim->_time0);
      _oldgatemode = _gatemode;
      _gatemode = moDIGITAL;
    }else{
    }
    assert(_gatemode == moDIGITAL);
    if (_sim->analysis_is_restore()) {
    }else if (_sim->analysis_is_static()) {
    }else{
    }
    if (!_sim->_bypass_ok
	|| _lastchangenode != OUTNODE
	|| _sim->analysis_is_static()
	|| _sim->analysis_is_restore()) {
      // when coming from tr_regress.
      // input nodes may be accepted (new value queued)
      // but not stabilised (tr_advance)
      LOGICVAL future_state = c->logic_eval(&n_(BEGIN_IN), net_nodes()-BEGIN_IN);
      //		         ^^^^^^^^^^
      LOGICVAL out = n_(OUTNODE)->lv();
      if ((out == lvXX || out == lvX0 || out == lvX1 || out == lvXZ || Ph == p_INIT_DC) &&
	  _sim->analysis_is_static()) {
	n_(OUTNODE)->force_initial_value(future_state);
	n_(OUTNODE)->set_good_quality("initial dc");
	n_(OUTNODE)->store_old_lv();
	/* This happens when initial DC is digital.
	 */
      }else if ((out == lvXX || out == lvX0 || out == lvX1 || out == lvXZ) &&
	  (_sim->analysis_is_restore())) { untested();
	n_(OUTNODE)->force_initial_value(future_state);
	n_(OUTNODE)->store_old_lv();
      }else if (future_state != n_(OUTNODE)->lv()) {
	if(future_state != lvXX){
	}else{ untested();
	}
	switch (future_state) {
	case lv00:	/*nothing*/		break;
	case lv0Z:
	case lv0X:
	case lv01: future_state=lv00;		break;
	case lv11:	/*nothing*/		break;
	case lv1Z:
	case lv1X:
	case lv10: future_state=lv11;		break;
	case lvZZ:	/*nothing*/		break;
	case lvZ1:
	case lvZX:
	case lvZ0: future_state=lvZZ;		break;
	case lvXX:	/*nothing*/		break;
	case lvX1: future_state=lvX1;		break;
	case lvXZ: future_state=lvXZ;		break;
	case lvX0: future_state=lvX0;		break;
	}
	/* This handling of rising and falling may seem backwards.
	 * These states occur when the value has been contaminated 
	 * by another pending action.  The "old" value is the
	 * value without this contamination.
	 * This code is planned for replacement as part of VHDL/Verilog
	 * conversion, so the kluge stays in for now.
	 */
	// assert(future_state.lv_old() == future_state.lv_future());
	if (future_state == lvX1 || future_state == lvX0 || future_state == lvXZ){ itested();
	  // regressed to a glitch. still a glitch.
	  if(n_(OUTNODE)->lv() == lvXX) { itested();
	  }else if(n_(OUTNODE)->lv() == future_state){ untested();
	  }else if(!_sim->_time0){ untested();
	  }else{ untested();
	  }
	}else if (n_(OUTNODE)->lv() == lvXX ||
	    future_state.lv_future_() != n_(OUTNODE)->lv().lv_future_()) {
	  double dly;
	  if(_delay){itested();
	    // getting here when using __assign, __udp below.
	    dly = *_delay;
	  }else{
	    dly = c->_real_delay;
	  }
	  //assert(future_state == n_(OUTNODE).lv_future());
	  n_(OUTNODE)->set_event(dly, future_state, this);
	  if (_lastchangenode == OUTNODE) {untested();
	    unreachable();
	    error(bDANGER, "%s:%u:%g non-event state change to %d\n",
		  long_label().c_str(), _sim->iteration_tag(), _sim->_time0, int(future_state));
	  }else{
	    // normal tr accept
	  }
	}else{
	}
      }else{
      }
    }else{
    }
    n_(OUTNODE)->store_old_last_change_time();
    n_(OUTNODE)->store_old_lv(); // needed? yes
  }
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::ac_iwant_matrix()
{
  if (subckt()) {
    subckt()->ac_iwant_matrix();
  }else{
  }
}
/*--------------------------------------------------------------------------*/
void DEV_LOGIC::ac_begin()
{untested();
  if (subckt()) {untested();
    subckt()->ac_begin();
  }else{untested();
    error(bWARNING, long_label() + ": no logic in AC analysis\n");
  }
}
/*--------------------------------------------------------------------------*/
double DEV_LOGIC::tr_probe_num(const std::string& what)const
{
  return n_(OUTNODE)->tr_probe_num(what);
}
/*--------------------------------------------------------------------------*/
XPROBE DEV_LOGIC::ac_probe_ext(const std::string& what)const
{untested();
  return n_(OUTNODE)->ac_probe_ext(what);
}
/*--------------------------------------------------------------------------*/
bool DEV_LOGIC::want_analog()const
{
  return subckt() &&
    ((OPT::mode == moANALOG) || (OPT::mode == moMIXED && _quality != qGOOD));
}
/*--------------------------------------------------------------------------*/
bool DEV_LOGIC::want_digital()const
{
  return !subckt() ||
    ((OPT::mode == moDIGITAL) || (OPT::mode == moMIXED && _quality == qGOOD));
}
/*--------------------------------------------------------------------------*/
int DEV_LOGIC::_count = -1;
/*--------------------------------------------------------------------------*/
static LOGIC_NONE Default_LOGIC(CC_STATIC);
static DEV_LOGIC p1(&Default_LOGIC);
static DISPATCHER<CARD>::INSTALL d1(&device_dispatcher, "logic|__assign|__udp", &p1);

static LOGIC_AND  c_and(CC_STATIC);
DISPATCHER<COMMON_COMPONENT>::INSTALL dc_and(&bm_dispatcher, "and", &c_and);
static DEV_LOGIC d_and(&c_and);
static DISPATCHER<CARD>::INSTALL dd_and(&device_dispatcher, "and", &d_and);

static LOGIC_NAND c_nand(CC_STATIC);
DISPATCHER<COMMON_COMPONENT>::INSTALL dc_nand(&bm_dispatcher, "nand", &c_nand);
static DEV_LOGIC d_nand(&c_nand);
static DISPATCHER<CARD>::INSTALL dd_nand(&device_dispatcher, "nand", &d_nand);

static LOGIC_OR   c_or(CC_STATIC);
DISPATCHER<COMMON_COMPONENT>::INSTALL dc_or(&bm_dispatcher, "or", &c_or);
static DEV_LOGIC d_or(&c_or);
static DISPATCHER<CARD>::INSTALL dd_or(&device_dispatcher, "or", &d_or);

static LOGIC_NOR  c_nor(CC_STATIC);
DISPATCHER<COMMON_COMPONENT>::INSTALL dc_nor(&bm_dispatcher, "nor", &c_nor);
static DEV_LOGIC d_nor(&c_nor);
static DISPATCHER<CARD>::INSTALL dd_nor(&device_dispatcher, "nor", &d_nor);

static LOGIC_XOR  c_xor(CC_STATIC);
DISPATCHER<COMMON_COMPONENT>::INSTALL dc_xor(&bm_dispatcher, "xor", &c_xor);
static DEV_LOGIC d_xor(&c_xor);
static DISPATCHER<CARD>::INSTALL dd_xor(&device_dispatcher, "xor", &d_xor);

static LOGIC_XNOR c_xnor(CC_STATIC);
DISPATCHER<COMMON_COMPONENT>::INSTALL dc_xnor(&bm_dispatcher, "xnor", &c_xnor);
static DEV_LOGIC d_xnor(&c_xnor);
static DISPATCHER<CARD>::INSTALL dd_xnor(&device_dispatcher, "xnor", &d_xnor);

static LOGIC_INV  c_inv(CC_STATIC);
DISPATCHER<COMMON_COMPONENT>::INSTALL dc_inv(&bm_dispatcher, "inv", &c_inv);
static DEV_LOGIC d_inv(&c_inv);
static DISPATCHER<CARD>::INSTALL dd_inv(&device_dispatcher, "inv", &d_inv);

static MODEL_LOGIC p2(&p1);
static DISPATCHER<MODEL_CARD>::INSTALL d2(&model_dispatcher, "logic", &p2);
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
// vim:ts=8:sw=2:noet:

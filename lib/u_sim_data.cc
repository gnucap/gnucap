/*$Id: u_sim_data.cc 2016/03/23 al $ -*- C++ -*-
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
 * aux functions associated with the SIM class
 */
//testing=script 2015.01.28
#include "globals.h"
#include "m_wave.h"
#include "m_random.h"
#include "u_nodemap.h"
#include "u_status.h"
#include "e_cardlist.h"
#include "e_usernode.h"
#include "c_comand.h"
/*--------------------------------------------------------------------------*/
SIM_DATA::SIM_DATA() : CMD(),
   _eq(),
   _loadq(),
   _acceptq(),
   _evalq1(),
   _evalq2(),
   _late_evalq(),
   _has_op(s_NONE)
{
  _evalq = &_evalq1;
  _evalq_uc = &_evalq2;
  std::fill_n(_iter, iCOUNT, 0);
}
/*--------------------------------------------------------------------------*/
SIM_DATA::SIM_DATA(SIM_DATA const& p) : CMD(p)
{
  std::copy_n(p._iter, iCOUNT, _iter);
  if(&p == _sim){
  }else{
  }
  if(_sim) {
    assert(_sim != this);
    _time0 = _sim->_time0;
    _freq = _sim->_freq;
    _damp = _sim-> _damp;
    _dtmin = _sim->_dtmin;
    _bypass_ok = _sim->_bypass_ok;
    _fulldamp = _sim->_fulldamp;
    _last_time = _sim->_last_time;
    _freezetime = _sim->_freezetime;
    std::copy_n(_sim->_iter, iCOUNT, _iter);
    _user_nodes = _sim->_user_nodes;
    _subckt_nodes = _sim->_subckt_nodes;
    _model_nodes = _sim->_model_nodes;
    _jomega = _sim->_jomega;
    _limiting = _sim->_limiting;
    _vmax = _sim->_vmax;
    _vmin = _sim->_vmin;
    _uic = _sim->_uic;
    _inc_mode = _sim->_inc_mode;
    _mode = _sim->_mode;
    _phase = _sim->_phase;
    std::swap(_sim->_nm, _nm);
    std::swap(_sim->_i, _i);
    std::swap(_sim->_v0, _v0);
    std::swap(_sim->_vt1, _vt1);
    std::swap(_sim->_ac, _ac);
    std::swap(_sim->_noise, _noise);
    std::swap(_sim->_nstat, _nstat);
    std::swap(_sim->_nodes, _nodes);
    std::swap(_sim->_vdc, _vdc);
    std::swap(_sim->_evalq1, _evalq1);
    std::swap(_sim->_evalq2, _evalq2);
    std::swap(_sim->_loadq, _loadq);
    std::swap(_sim->_eq, _eq);

    std::swap(_sim->_waves, _waves);
    _has_op = _sim->_has_op;
    trace1("SIM_DATA", matrix_nodes());
    _lu.set_owner(this);
    _acx.set_owner(this);
  }else{
    _lu.set_owner(this);
    _acx.set_owner(this);
  }

  _evalq = &_evalq1;
  _evalq_uc = &_evalq2;

  _sim = this;
}
/*--------------------------------------------------------------------------*/
SIM_DATA::~SIM_DATA()
{
  if (_nm) {unreachable();
    delete [] _nm;
    _nm = nullptr;
  }else{
  }
  if (_i) {unreachable();
    delete [] _i;
    _i = nullptr;
  }else{
  }
  if (_v0) {unreachable();
    delete [] _v0;
    _v0 = nullptr;
  }else{
  }
  if (_vt1) {unreachable();
    delete [] _vt1;
    _vt1 = nullptr;
  }else{
  }
  if (_ac) {unreachable();
    delete [] _ac;
    _ac = nullptr;
  }else{
  }
  if (_noise) {unreachable();
    delete [] _noise;
    _noise = nullptr;
  }else{
  }
  if (_nstat) {unreachable();
    _nstat = false;
  }else{
  }
  if (_vdc) {unreachable();
    delete [] _vdc;
    _vdc = nullptr;
  }else{
  }
  //assert(_eq.empty()); //not empty means an analysis ended with an unhandled event
			 // could be DC, could be tran with event time past the end
  //assert(_loadq.empty());
  if(_loadq.empty()){
  }else{
    incomplete();
  }
  // assert(_acceptq.empty());
  assert(_evalq1.empty());
  assert(_evalq2.empty());
  assert(_late_evalq.empty());
  assert(_evalq);
  assert(_evalq_uc);
  _evalq = nullptr;
  _evalq_uc = nullptr;

  if (_waves) {
    delete [] _waves;
    _waves = nullptr;
  }else{
  }

  if(CKT_BASE::_sim == this){
    CKT_BASE::_sim = nullptr;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
extern NODE ground_node;
/*--------------------------------------------------------------------------*/
int SIM_DATA::init_node_count(int user, int sub, int mod)
{
  trace3("init_node_count", user, sub, mod);
  _user_nodes=user;
  _subckt_nodes=sub;
  _model_nodes=mod;
  _nodes.resize(user+sub+mod+1);
  _nodes[0] = &ground_node;
  return int(_nodes.size()-1);
}
/*--------------------------------------------------------------------------*/
int SIM_DATA::new_node()
{
  _nodes.push_back(node_t());
  return int(_nodes.size()) - 1;
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::set_limit()
{
  for (int ii = 1;  ii < matrix_nodes();  ++ii) {
    set_limit(_v0[ii]);
  }
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::set_limit(double v)
{
  if (v+.4 > _vmax) {
    _vmax = v+.5;
    error(bTRACE, "new max = %g, new limit = %g\n", v, _vmax);
  }
  if (v-.4 < _vmin) {
    _vmin = v-.5;
    error(bTRACE, "new min = %g, new limit = %g\n", v, _vmin);
  }
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::clear_limit()
{
  _vmax = OPT::vmax;
  _vmin = OPT::vmin;
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::keep_voltages()
{
  if (!_freezetime) {
    for (int ii = 1;  ii < matrix_nodes();  ++ii) {
      _vdc[ii] = _v0[ii];
    }
    _last_time = (_time0 > 0.) ? _time0 : 0.;
  }else{untested();
    //BUG// probably incorrect
  }
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::restore_voltages()
{
  for (int ii = 1;  ii < matrix_nodes();  ++ii) {
    _vt1[ii] = _v0[ii] = _vdc[ii];
  }
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::zero_voltages()
{
  for (int ii = 1;  ii < matrix_nodes();  ++ii) {
    _vt1[ii] = _v0[ii] = _vdc[ii] = _i[ii] = 0.;
  }
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
/* map__nodes: map intermediate node number to internal node number.
 * Ideally, this function would find some near-optimal order
 * and squash out gaps.
 */
void SIM_DATA::map__nodes(CARD_LIST* scope)
{
  assert(scope);
  if (scope == &CARD_LIST::card_list) {
  }else{itested();
  }
  assert(!_nm);
  _nm = new int[matrix_nodes()];
  _nm[0] = 0;
  for (int node = 1;  node < matrix_nodes();  ++node) {
    _nm[node] = INVALID_NODE;
  }
  ::status.order.reset().start();
  try{
    CMD::command("order_" + OPT::order, scope);
  }catch(Exception const&){ untested();
    error(bDANGER, "invalid order spec " + OPT::order);
  }
  ::status.order.stop();

  // perhaps _nm should be stored in _nodes only.
  for(auto& node : _nodes){
    node.map(); // set m_ from _nm
  }
}
/*--------------------------------------------------------------------------*/
/* prepare top level for node mapping
 * reset top level device ports to what was read in.
 */
static void clear_top_nodes(CARD_LIST* scope)
{
  assert(scope);
  if (scope == &CARD_LIST::card_list) {
  }else{itested();
  }
  assert(scope->nodes());
  NODE_MAP& top_nodes = *scope->nodes();
  // assert(top_nodes[0].n_() == &ground_node);
  for (NODE_MAP::iterator p = top_nodes.begin(); p != top_nodes.end(); ++p ){
    NODE* n = (*p).second;
    USER_NODE* un = prechecked_cast<USER_NODE*>(n);
    assert(un);
    assert(n->net_nodes()==1);

    n->n_(0).clear(); // TODO: set type.
  }

  static NODE* wire = node_dispatcher["wire"];
  assert(wire);
  for (int i=0; i<top_nodes.size(); ++i) {
    node_t none;
    top_nodes[i] = none;
    top_nodes[i].set_type(wire);
  }
#if 0
  top_nodes[0].set_to_ground(nullptr); // link_to(top_nodes["0"]);
#else
  top_nodes[0] = &ground_node;
  assert(ground_node.matrix_number()==0);
  // assert(top_nodes[0].m_()==0);
  top_nodes[0].map();
  assert(top_nodes[0].m_()==0);
#endif
}
/*--------------------------------------------------------------------------*/
/* map USER_NODEs (top level only)
 */
static void map_user_nodes(CARD_LIST* scope)
{
  assert(scope);
  if (scope == &CARD_LIST::card_list) {
  }else{itested();
  }
  assert(scope->nodes());
  NODE_MAP& top_nodes = *scope->nodes();
  for (NODE_MAP::iterator p = top_nodes.begin(); p != top_nodes.end(); ++p ){
    NODE* n = (*p).second;
    USER_NODE* un = prechecked_cast<USER_NODE*>(n);
    assert(un);
    assert(n->net_nodes()==1);

    if(un->user_number()==0){
      n->n_(0).map_subckt_node(&top_nodes[0], nullptr);
    }else if(un->is_global()){
      // node has link. must be global.. map as usual
      n->n_(0).map_subckt_node(&top_nodes[0], nullptr);
    }else{
      // just link, but do not mark for allocation.
      int u = n->user_number();
      assert(u == n->n_(0).e_());
      n->n_(0).clear();
      n->n_(0).link_to(&top_nodes[u]);
    }
    assert((*p).first == n->short_label()); // BUG: redundant storage.
					    // use std::set and c++14?
  }

}
/*--------------------------------------------------------------------------*/
/* init: allocate, set up, etc ... for any type of simulation
 * also called by status and probe for access to internals and subckts
 */
void SIM_DATA::init(CARD_LIST* scope)
{
  CKT_BASE::_sim = this;
  assert(OPT::connect_rules);
  assert(scope);
  if (scope == &CARD_LIST::card_list) {
  }else{itested();
  }
  if (is_first_expand()) {
    uninit();
    init_node_count(0, 0, 0);
    clear_top_nodes(scope);
    scope->precalc_first();
    if(OPT::connect_rules->net_nodes() != int(node_dispatcher.size())) {
      // missed it, because not user supplied. expand anyway
      const_cast<CARD*>(OPT::connect_rules)->expand_first();
    }else{
    }
    scope->expand_first();
    scope->map_subckt_nodes(nullptr, nullptr);
    map_user_nodes(scope);
    scope->expand_();
    expand_last();
    alloc_hold_vectors(scope);
    scope->make_fanout();
    map__nodes(scope);
    scope->map_nodes();
    _aa.reinit(matrix_nodes()-1);
    _acx.reinit(matrix_nodes()-1);
    scope->tr_iwant_matrix();
    scope->ac_iwant_matrix();
    _last_time = 0;
  }else{
    random_seeds.clear();
    scope->precalc_first();
  }
  _aa.set_owner(this);
  _acx.set_owner(this);
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::expand_last()
{
  while (!_explast_q.empty()) {itested();
    _explast_q.front()->expand_last();
    _explast_q.pop_front();
  }
}
/*--------------------------------------------------------------------------*/
/* alloc_hold_vectors:
 * allocate space to hold data between commands.
 * for restart, convergence assistance, bias for AC, post-processing, etc.
 * must be done BEFORE deciding what array elements to allocate,
 * but after mapping
 * if they already exist, leave them alone to save data
 */
extern NODE ground_node;
void SIM_DATA::alloc_hold_vectors(CARD_LIST* scope)
{
  assert(is_first_expand());
  assert(scope);
  if (scope == &CARD_LIST::card_list) {
  }else{itested();
  }
  assert(scope->nodes());
  NODE_MAP& top_nodes = *scope->nodes();

  assert(!_nstat);
  _nstat = true;

  assert(top_nodes.size());
  for (int ii=top_nodes.size(); --ii;) {
    top_nodes[ii].allocate(1 /*bump user node count*/);
  }

  assert(ground_node.owner() == nullptr);
  assert(top_nodes[0].type() == &ground_node); // hack.
  for(auto p : top_nodes) {
    int idx = p.second->user_number();
    assert(idx!=INVALID_NODE);
    if( top_nodes[idx]){
      top_nodes[idx]->set_label(p.first);
      // assert(&top_nodes[idx] == &top_nodes[idx].root());
      p.second->n_(0).link_to(&top_nodes[idx]); // too late?
    }else{
    }
  }

  assert(!_vdc);
  _vdc = new double[matrix_nodes()];
  std::fill_n(_vdc, matrix_nodes(), 0);

  assert(_nstat);
  assert(_vdc);

  top_nodes[0].map();
  assert(top_nodes[0].m_()==0);
}
/*--------------------------------------------------------------------------*/
/* alloc_vectors:
 * these are new with every run and are discarded after the run.
 */
void SIM_DATA::alloc_vectors()
{
  assert(_evalq1.empty());
  assert(_evalq2.empty());
  assert(_evalq != _evalq_uc);

  assert(!_ac);
  assert(!_i);
  assert(!_v0);
  assert(!_vt1);

  _ac = new COMPLEX[matrix_nodes()];
  _noise = new COMPLEX[matrix_nodes()];
  _i   = new double[matrix_nodes()];
  _v0  = new double[matrix_nodes()];
  _vt1 = new double[matrix_nodes()];
  std::fill_n(_ac, matrix_nodes(), 0);
  std::fill_n(_noise, matrix_nodes(), 0);
  std::fill_n(_i,  matrix_nodes(), 0);
  std::fill_n(_v0, matrix_nodes(), 0);
  std::fill_n(_vt1,matrix_nodes(), 0);
}
/*--------------------------------------------------------------------------*/
void SIM_DATA::unalloc_vectors()
{
  _evalq1.clear();
  _evalq2.clear();
  delete [] _i;
  _i = nullptr;
  delete [] _v0;
  _v0 = nullptr;
  delete [] _vt1;
  _vt1 = nullptr;
  delete [] _ac;
  _ac = nullptr;
  delete [] _noise;
  _noise = nullptr;
  if(_vdc){
  }else{
  }
}
/*--------------------------------------------------------------------------*/
/* uninit: undo all the allocation associated with any simulation
 * called when the circuit changes after a run, so it needs a restart
 * may be called multiple times without damage to make sure it is clean
 */
void SIM_DATA::uninit()
{
  if (_vdc) {
    _acx.reinit(0);
    _aa.reinit(0);
    delete [] _vdc;
    _vdc = nullptr;
    _nstat = false;
    _nodes.clear();
    delete [] _nm;
    _nm = nullptr;
  }else{
    // assert(_acx.size() == 0);
    // assert(_aa.size() == 0);
    assert(!_nstat);
    assert(!_nm);
  }
  _has_op = s_NONE;
}
/*--------------------------------------------------------------------------*/
BSMATRIX<double> SIM_DATA::_aa;
BSMATRIX<double>& SIM_DATA::_lu(SIM_DATA::_aa);
BSMATRIX<COMPLEX> SIM_DATA::_acx;
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
// vim:ts=8:sw=2:noet:

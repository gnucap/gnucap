/*$Id: e_cardlist.cc $ -*- C++ -*-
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
 * Base class for "cards" in the circuit description file
 * This file contains functions that process a list of cards
 */
//testing=script 2006.07.10
#include "u_time_pair.h"
#include "u_nodemap.h"
#include "e_cardlist.h"
#include "e_node.h"
#include "e_model.h"
#include "m_union.h"
#ifndef NDEBUG
#include "d_coment.h"
#include "c_comand.h"
#endif
/*--------------------------------------------------------------------------*/
#define trace_func_comp() trace1(__func__, (**ci).short_label())
/*--------------------------------------------------------------------------*/
// dont bother with caching in small circuits
static size_t miss_min_size = 10;
/*--------------------------------------------------------------------------*/
CARD_LIST::CARD_LIST()
  :_parent(nullptr),
   _nm(new NODE_MAP),
   _params(nullptr)
{
  if(this == &card_list) {
    _nm->new_node("0");
    assert(_nm->size()==1);
  }else{
  }
  // assert(params());
}
/*--------------------------------------------------------------------------*/
CARD_LIST::CARD_LIST(const CARD* model, CARD* owner,
		     const CARD_LIST* scope, PARAM_LIST const* p)
  :_parent(nullptr),
   _params(nullptr)
{
  assert(model);
  assert(model->subckt());
  assert(owner);
  assert(!p || scope);

  set_verilog_math(model->subckt()->is_verilog_math());

  attach_params(p, scope);
  shallow_copy(model->subckt());
  //set_owner(owner);

  _nm = model->subckt()->nodes()->clone();
}
/*--------------------------------------------------------------------------*/
CARD_LIST::~CARD_LIST()
{
  clear_find_cache();
  erase_all();
  delete _nm;
  if (!_parent) {
    delete _params;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
PARAM_LIST* CARD_LIST::params()
{
  if (_params) {
  }else if(_parent){ untested();
    assert(_params);
  }else{
    _params = new PARAM_LIST;
  }
  return _params;
}
/*--------------------------------------------------------------------------*/
PARAM_LIST const* CARD_LIST::params()const
{
  if (_params) {
    return _params;
  }else{
    static PARAM_LIST empty_params;
    return &empty_params;
  }
}
/*--------------------------------------------------------------------------*/
CARD_LIST::iterator CARD_LIST::find_again(const std::string& short_name,
					  CARD_LIST::iterator Begin)
{
  return notstd::find_ptr(Begin, end(), short_name);
}
/*--------------------------------------------------------------------------*/
CARD_LIST::reverse_iterator CARD_LIST::rfind_again(
    const std::string& short_name, CARD_LIST::reverse_iterator Begin)
{
  return notstd::find_ptr(Begin, rend(), short_name);
}
/*--------------------------------------------------------------------------*/
CARD_LIST::const_iterator CARD_LIST::find_again(const std::string& short_name,
						CARD_LIST::const_iterator Begin)const
{
  return notstd::find_ptr(Begin, end(), short_name);
}
/*--------------------------------------------------------------------------*/
CARD_LIST::const_reverse_iterator CARD_LIST::rfind_again(
    const std::string& short_name, CARD_LIST::const_reverse_iterator Begin) const
{
  return notstd::find_ptr(Begin, rend(), short_name);
}
/*--------------------------------------------------------------------------*/
CARD_LIST::iterator CARD_LIST::find_(const std::string& name)
{
  bool miss = false;

  if(!_misses) {
  }else if(_misses->count(name)) {
    miss = true;
  }else if(OPT::case_insensitive) {
    std::string low = name;
    notstd::to_lower(&low);
    if(_misses->count(low)) { untested();
      miss = true;
    }else{
    }
  }else{
  }

  if(miss){
    return end();
  }else{
    CARD_LIST::iterator r = find_again(name, begin());
    if(r == end()) {
      record_miss(name);
    }else{
    }
    return r;
  }
}
/*--------------------------------------------------------------------------*/
CARD_LIST::reverse_iterator CARD_LIST::rfind_(const std::string& name)
{
  bool miss = false;

  if(!_misses) {
  }else if(_misses->count(name)) {
    miss = true;
  }else if(OPT::case_insensitive) {
    std::string low = name;
    notstd::to_lower(&low);
    if(_misses->count(low)) { untested();
      miss = true;
    }else{
    }
  }else{
  }

  if(miss){
    return rend();
  }else{
    CARD_LIST::reverse_iterator r = rfind_again(name, rbegin());
    if(r == rend()) {
      record_miss(name);
    }else{
    }
    return r;
  }
}
/*--------------------------------------------------------------------------*/
void CARD_LIST::record_miss(std::string const& name)
{
  if(size() < miss_min_size){
  }else{
    if(_misses){
    }else{
      _misses = new std::set<std::string>;
    }
    _misses->insert(name);
  }
}
/*--------------------------------------------------------------------------*/
CARD_LIST& CARD_LIST::erase(iterator ci)
{
  assert(ci != end());
  if (*ci) {
    (*ci)->purge();
    delete *ci;
  }else{ itested();
  }
  _cl.erase(ci);
  return *this;
}
/*--------------------------------------------------------------------------*/
CARD_LIST& CARD_LIST::erase(CARD* c)
{
  if (c) {
    c->purge();
    delete c;
    _cl.remove(c);
  }else{untested();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* erase_all: empty the list, destroy contents
 * Beware: something else may be pointing to them, leaving dangling ptr.
 */
CARD_LIST& CARD_LIST::erase_all()
{
  while (!_cl.empty()) {
    if (_cl.back()) {
      _cl.back()->purge();
      delete _cl.back();
    }else{ itested();
    }
    _cl.pop_back();
  }
  if (!_parent) {
    delete _params;
    _params = nullptr;
  }else{
  }
  if(_nm) {
    _nm->clear();
    if(this == &card_list) {
      _nm->new_node("0");
    }else{
    }
  }else{ untested();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
CARD_LIST& CARD_LIST::set_owner(CARD* owner)
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).set_owner(owner);
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* set_slave: set a whole circuit to "slave" mode.
 * Only useful for subckts.
 */
CARD_LIST& CARD_LIST::set_slave()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).set_slave();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* expand_first: prepare for expansion.
 */
CARD_LIST& CARD_LIST::expand_first()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).expand_first();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* expand: expand (flatten) a list of components (subckts)
 * Scan component list.  Expand each subckt: create actual elements
 * for flat representation to use for simulation.
 */
CARD_LIST& CARD_LIST::expand()
{
  precalc_first();
  expand_first();
  return expand_();
}
/*--------------------------------------------------------------------------*/
/* expand_: like expand, but without {precalc,expand}_first
 */
CARD_LIST& CARD_LIST::expand_()
{
  expand__();
  // fill in missing nodes.
  assert(nodes());
  for(int i = nodes()->size(); i;) {
    int select_counter = this==&CARD_LIST::card_list;
    nodes()->at(--i).allocate(select_counter);
  }
  // fill_in_nodes(this);

  return *this;
}
/*--------------------------------------------------------------------------*/
/* expand__: like expand_, but without node allocation
 */
CARD_LIST& CARD_LIST::expand__()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).expand();
  }

  for (iterator ci=begin(); ci!=end(); ++ci) {
    CARD* d = (*ci)->deflate();

    if(d == (*ci)){
    }else{itested();
      assert(d->owner() == (*ci)->owner());
      (*ci)->purge();
      delete *ci;
      *ci = d;
    }
  }

  return *this;
}
/*--------------------------------------------------------------------------*/
CARD_LIST& CARD_LIST::make_fanout()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).make_fanout();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
CARD_LIST& CARD_LIST::precalc_first()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).precalc_first();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
CARD_LIST& CARD_LIST::precalc_last()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).precalc_last();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* map_nodes: create mapping between user node names and internal numbers
 */
CARD_LIST& CARD_LIST::map_nodes()
{
  if(_nm){
    // needed for probes
    _nm->map_nodes();
  }else{ untested();
  }
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).map_nodes();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_iwant_matrix: allocate solution matrix
 * also sets some flags for mixed-mode
 */
CARD_LIST& CARD_LIST::tr_iwant_matrix()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_iwant_matrix();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_begin: first pass on a new transient simulation (initial DC)
 */
CARD_LIST& CARD_LIST::tr_begin()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_begin();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_restore: first pass on restarting a transient simulation
 */
CARD_LIST& CARD_LIST::tr_restore()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_restore();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* dc_advance: first pass on a new step in a dc sweep
 */
CARD_LIST& CARD_LIST::dc_advance()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).dc_advance();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_advance: first pass on a new time step
 */
CARD_LIST& CARD_LIST::tr_advance()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    if ((**ci).tr_needs_advance()) {
      (**ci).tr_advance();
    }else{untested();
    }
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_advance_recursive:
 */
CARD_LIST& CARD_LIST::tr_advance_recursive()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_advance_recursive();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_regress: throw away the last result and try again, first pass on redo
 */
CARD_LIST& CARD_LIST::tr_regress()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_regress();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_needs_eval: determine if anything needs to be evaluated
 */
bool CARD_LIST::tr_needs_eval()const
{
  for (const_iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    if ((**ci).tr_needs_eval()) {
      return true;
    }else{itested();
    }
  }
  {itested();
  }
  return false;
}
/*--------------------------------------------------------------------------*/
/* tr_queue_eval: build evaluator queue
 */
CARD_LIST& CARD_LIST::tr_queue_eval()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_queue_eval();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_eval: evaluate a list of models
 * evaluates a list (or sublist), checks convergence, etc.
 * does not load the matrix
 * argument is the head of the netlist.
 * recursively called to evaluate subcircuits
 */
bool CARD_LIST::do_tr()
{
  bool isconverged = true;
  if (OPT::bypass) {
    for (iterator ci=begin(); ci!=end(); ++ci) {
      trace_func_comp();
      if ((**ci).tr_needs_eval()) {
	isconverged &= (**ci).do_tr();
      }else{
      }
    }
  }else{
    for (iterator ci=begin(); ci!=end(); ++ci) {
      trace_func_comp();
      isconverged &= (**ci).do_tr();
    }
  }
  return isconverged;
}
/*--------------------------------------------------------------------------*/
/* tr_load: load list of models to the matrix
 * recursively called to load subcircuits
 * Called only when either !OPT::traceload or !SIM::inc_mode
 */
CARD_LIST& CARD_LIST::tr_load()
{
  if (CKT_BASE::_sim->is_inc_mode()) { untested();
    assert(!OPT::traceload);
    for (iterator ci=begin(); ci!=end(); ++ci) {itested();
      trace_func_comp();
      CARD* brh = *ci;
      if (!brh->is_constant()) {itested();
	brh->tr_load();
      }else{itested();
      }
    }
  }else{
    for (iterator ci=begin(); ci!=end(); ++ci) {
      trace_func_comp();
      CARD* brh = *ci;
      brh->tr_load();
    }
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
TIME_PAIR CARD_LIST::tr_review()
{
  TIME_PAIR time_by;
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    time_by.min((**ci).tr_review());
  }
  return time_by;
}
/*--------------------------------------------------------------------------*/
/* tr_accept: final acceptance of a time step, before moving on
 */
CARD_LIST& CARD_LIST::tr_accept()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_accept();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_unload: remove a list of models from the matrix
 * recursively called to unload subcircuits
 */
CARD_LIST& CARD_LIST::tr_unload()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_unload();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* dc_final: run after a simulation has completed
 */
CARD_LIST& CARD_LIST::dc_final()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).dc_final();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* tr_final: run after a simulation has completed
 */
CARD_LIST& CARD_LIST::tr_final()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).tr_final();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* ac_iwant_matrix: allocate solution matrix
 */
CARD_LIST& CARD_LIST::ac_iwant_matrix()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).ac_iwant_matrix();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* ac_begin: first pass on a new ac simulation
 */
CARD_LIST& CARD_LIST::ac_begin()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).ac_begin();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
CARD_LIST& CARD_LIST::do_ac()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).do_ac();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* ac_load: load list of models to the matrix
 * recursively called to load subcircuits
 */
CARD_LIST& CARD_LIST::ac_load()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).ac_load();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* ac_final: run after a simulation has completed
 */
CARD_LIST& CARD_LIST::ac_final()
{
  for (iterator ci=begin(); ci!=end(); ++ci) {
    trace_func_comp();
    (**ci).ac_final();
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
/* noise_num: collect noise contributions
 */
double CARD_LIST::noise_num(std::string const& what) const
{itested();
  double ret = 0.;
  for (const_iterator ci=begin(); ci!=end(); ++ci) {itested();
    trace_func_comp();
    if ((**ci).is_device()) {itested();
      double pwr = (**ci).noise_num(what);
      trace2("CARD_LIST::noise_num", (*ci)->long_label(), pwr);
      ret += pwr;
    }else{itested();
    }
  }
  trace1("CARD_LIST::noise_num total", ret);
  return ret;
}
/*--------------------------------------------------------------------------*/
void CARD_LIST::attach_params(PARAM_LIST const* p, const CARD_LIST* scope)
{
  if (p) {
    assert(scope);
    if (_params) {
      delete _params;
      _params = nullptr;
    }else{itested();
    }
    _params = new PARAM_LIST;
    _params->eval_copy(*p, scope->params());
  }else{
  }
}
/*--------------------------------------------------------------------------*/
void CARD_LIST::shallow_copy(const CARD_LIST* p)
{
  assert(p);
  _parent = p;
  clear_find_cache();
  for (const_iterator ci = p->begin(); ci != p->end(); ++ci) {
    trace_func_comp();
    if ((**ci).is_device() || dynamic_cast<MODEL_CARD*>(*ci)) {
      CARD* copy = (**ci).clone();
      push_back(copy);
    }else{
    }
  }
}
/*--------------------------------------------------------------------------*/
static void connect_ports(NODE_MAP& nodes, CARD const* owner, CARD const* model)
{
  int nn = model->net_nodes();
  int num_nodes_in_subckt = nodes.size();
  for (int port = 0; port < nn; ++port) {
    assert(model->n_(port).e_() <= num_nodes_in_subckt);
    //assert(model->n_(port).e_() == port+1);
    int idx = model->n_(port).e_();
    if(owner->n_(port).is_connected()){
      build_union(&nodes[idx], &owner->n_(port));

#if 0
      // BUG. what if two types?
      if(!nodes[idx].n_()){
      }else if(nodes[idx]->type_number() != INVALID_NODE){ untested();
	owner->n_(port) = nodes[idx];
      }else{ untested();
      }

      if(nodes[idx].is_input()){ untested();
      }else{
      }
      if(nodes[idx].is_output()){ untested();
      }else{
      }
      owner->n_(port).set_dir(nodes[idx]);
#endif

    }else{
      // floating?
    }
  }
}
/*--------------------------------------------------------------------------*/
// set up the map of external to expanded node numbers
void CARD_LIST::map_subckt_nodes(const CARD* model, const CARD* owner)
{
  if(owner){
    assert(model);
    assert(model->subckt());
    assert(model->subckt()->nodes());
  }else{
    // top level
  }
  //assert(owner->subckt());
  //assert(owner->subckt() == this);
  if(&CARD_LIST::card_list == this){
  }else if(!owner){ untested();
    incomplete(); // probably
  }else if(owner->subckt()) {
    assert(owner->subckt() == this);
  }else{
    // coming from e_card.cc:253, presumably
  }

  assert(nodes());

  NODE_MAP& node_map = *nodes();

  if(owner){
    connect_ports(node_map, owner, model);
  }else{
  }

  // scan the list, map the nodes
  for (CARD_LIST::iterator ci = begin(); ci != end(); ++ci) {
    // for each card in card_list
    if ((**ci).is_device()) {
      for (int ii = 0;  ii < (**ci).net_nodes();  ++ii) {
	// for each connection node in card
	(**ci).n_(ii).map_subckt_node(&node_map[0], owner);
	// assert(&node_map[(**ci).n_(ii).e_()].root() == &(**ci).n_(ii).root());
      }
    }else{
      assert(!(**ci).net_nodes());
      assert(dynamic_cast<MODEL_CARD*>(*ci)
	   ||dynamic_cast<DEV_COMMENT*>(*ci)
	   ||dynamic_cast<NODE*>(*ci)
	   ||dynamic_cast<DEV_DOT*>(*ci) // BUG?
	   ||dynamic_cast<CMD*>(*ci));
    }
  }
}
/*--------------------------------------------------------------------------*/
bool CARD_LIST::is_verilog_math() const
{
  return _params && _params->is_verilog();
}
/*--------------------------------------------------------------------------*/
void CARD_LIST::set_verilog_math(bool m)
{
  params();
  assert(_params);
  _params->set_verilog(m);
}
/*--------------------------------------------------------------------------*/
void CARD_LIST::add_to_find_cache(CARD* c)
{
  assert(c);
  if(_misses){ itested();
    // this is really needed in repeat finds during sckt parse.
    // (most calls are no-ops)
    std::string name = c->short_label();
    _misses->erase(name);
    notstd::to_lower(&name);
    _misses->erase(name);
  }else{
  }
}
/*--------------------------------------------------------------------------*/
void CARD_LIST::clear_find_cache()
{
  delete _misses;
  _misses = nullptr;
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
// vim:ts=8:sw=2:noet:

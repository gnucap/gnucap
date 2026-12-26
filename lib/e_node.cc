/*$Id: e_node.cc $ -*- C++ -*-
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
 * node probes
 */
//testing=script,sparse 2006.07.11
#include "m_union.h"
#include "u_nodemap.h"
#include "u_xprobe.h"
#include "e_cardlist.h"
#include "e_card.h"
#include "e_aux.h"
#include "e_logicnode.h"
#ifndef NDEBUG
#include "e_node_type.h"
#endif
#include "e_matrixnode.h"
#include "globals.h"
#include "m_union.h"
#include "e_usernode.h" // BUG
#include "e_subckt.h" // counter kludge
/*--------------------------------------------------------------------------*/
/* constructor taking a pointer : it must be valid
 * supposedly not used, but used by a required function that is also not used
 */
NODE::NODE(const NODE* p)
  :CARD(*p)
{ untested();
  unreachable();
}
/*--------------------------------------------------------------------------*/
node_t::node_t(node_t& p)
  :_nnn(p._nnn),
   _link(p._link),
   _index(p._index),
   _m(p._m)
{
  assert(!_own);
  if(_nnn){
    _nnn = nullptr;
    _link = &p;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
NODE::~NODE()
{
  if(subckt()){
    for(auto&i : *subckt()){
      i = nullptr;
    }
  }else{
  }
}
/*--------------------------------------------------------------------------*/
void NODE::tr_advance_recursive()
{
  if(!subckt()){
//    error(bTRACE, "adv: no fanout " + long_label() + "\n");
  }else if (tr_needs_advance()) {
    subckt()->tr_advance_recursive();
  }else{
  }
}
/*--------------------------------------------------------------------------*/
node_t::node_t(const node_t& p)
  :_nnn(p._nnn),
   _link(p._link),
   _index(p._index),
   _m(p._m)
{
}
/*--------------------------------------------------------------------------*/
node_t::node_t(node_t&& p)
  :_nnn(p._nnn),
   _link(p._link),
   _index(p._index),
   _m(p._m)
{
  if(p._link == &p) { untested();
    _link = this;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
#ifndef NDEBUG
extern NODE ground_node;
#endif
node_t::node_t(NODE* n)
  :_nnn(n),
   _index(n->user_number()),
   _m(n->matrix_number())
{
  assert(n!=&ground_node || _m==0);
}
/*--------------------------------------------------------------------------*/
node_t& node_t::operator=(node_t& p)
{
  if(_own){
    delete _nnn;
  }else{
  }
  _nnn = nullptr;

  if(!p.n_()){
    _link = p._link;
  }else{
    _link = &p;
  }

  _index = p._index;// wrong scope ??
  _m   = p._m;
  _own = false;
  assert(!_link || !_nnn);
  return *this;
}
/*--------------------------------------------------------------------------*/
node_t& node_t::operator=(const node_t& p)
{
  if(!p.n_()){
    return operator=(const_cast<node_t&>(p));
  }else{ itested();
    // assert(dynamic_cast<USER_NODE const*>(p.n_()));
    clear();
    _dir = dir_none;
    _nnn = p._nnn;
    _index = p._index;
    assert(!p._link);
    return *this;
  }
}
/*--------------------------------------------------------------------------*/
node_t& node_t::operator=(node_t&& p)
{
  _nnn   = nullptr; // p._nnn;
  _link   = p._link;
  _index = p._index;
  _m   = p._m;
  _own = false;

  if(p._link == &p) { untested();
    _link = this;
  }else{
  }
  assert(!_link || !_nnn);
  return *this;
}
/*--------------------------------------------------------------------------*/
// ordinary pointer assignment
node_t& node_t::operator=(NODE* n)
{
  assert(!_link || _link == this || !n);
  _dir = dir_none;
  // clear();
  if(!_nnn){
    _own = false;
  }else if(_own){ untested();
    _nnn->purge();
    delete _nnn;
    _own = false;
  }else{
  }
  _link = nullptr;
  _nnn = n;

  if(n){
    _index = n->user_number();
  }else{ itested();
    _index = INVALID_NODE;
    _m = INVALID_NODE;
    assert(!is_connected());
  }
  return *this;
}
/*--------------------------------------------------------------------------*/
// take ownership
node_t& node_t::set_own(NODE* n)
{
  assert(n != &ground_node);
  operator=(n);
  _own = true; // take ownership.
  return *this;
}
/*--------------------------------------------------------------------------*/
extern NODE ground_node;
NODE& node_t::data()const
{
  if(_nnn) {
    return *_nnn;
  }else if(auto e = root()._nnn){
    return *e;
  }else{
    // why ground?
    return ground_node;
  }
  unreachable();
}
/*--------------------------------------------------------------------------*/
double NODE::tr_probe_num(const std::string& x)const
{
  if (Umatch(x, "v ")) {
    assert(!is_digital());
    // return v0(); denoised
    if(is_digital()){ untested();
      return NOT_VALID;
    }else{
      return floor(v0()/OPT::vfloor + .5) * OPT::vfloor;
    }
  }else if (Umatch(x, "z ")) {
    return port_impedance(node_t(const_cast<NODE*>(this)), node_t(&ground_node), _sim->_aa, 0.);
  }else if (Umatch(x, "l{ogic} |la{stchange} |fi{naltime} |di{ter} |ai{ter} |count ")) {
    return NOT_VALID;
  }else if (Umatch(x, "mdy ")) {
    // matrix diagonal admittance
    const BSMATRIX<double>&  aaa = _sim->_aa;
    return aaa.solver()->d(m_());
  }else if (Umatch(x, "mdz ")) {
    // matrix diagonal impedance
    const BSMATRIX<double>&  aaa = _sim->_aa;
    return 1/aaa.d(m_());
  }else if (Umatch(x, "zero ")) {
    // fake probe: 0.0
    return 0.0;
  }else if (Umatch(x, "pdz ")) {
    // fake probe 1/0 .. positive divide by zero = Infinity
    double z1 = tr_probe_num("zero ");
    return 1.0/z1;
  }else if (Umatch(x, "ndz ")) {
    // fake probe -1/0 .. negative divide by zero = -Infinity
    double z1 = tr_probe_num("zero ");
    return -1.0/z1;
  }else if (Umatch(x, "nan ")) {
    // fake probe 0/0 = NaN
    double z1 = tr_probe_num("zero ");
    double z2 = tr_probe_num("zero ");
    return z1/z2;
  }else{itested();
    return CARD::tr_probe_num(x);
  }
}
/*--------------------------------------------------------------------------*/
XPROBE NODE::ac_probe_ext(const std::string& x)const
{
  if (Umatch(x, "v ")) {
    return XPROBE(vac());
  }else if (Umatch(x, "z ")) {
    return XPROBE(port_impedance(node_t(const_cast<NODE*>(this)),
				 node_t(&ground_node), _sim->_acx, COMPLEX(0.)));
  }else{untested();
    return CARD::ac_probe_ext(x);
  }
}
/*--------------------------------------------------------------------------*/
/* new_node: a raw new node, as when a netlist is parsed
 * It's only "new" if this is the first use in this scope.
 * If it is not the first use of this node, it makes a connection.
 */
void node_t::new_node(const std::string& node_name, const CARD* Owner)
{
  if (_nnn) { untested();
    // Repeat assign to this port, must be by name.  Probably an error.
    // Just clobber it.  Might be a leak but probably isn't.
  }else{
    // proper first assign to this port.  The usual case.
  }
  CARD_LIST const* scope; // the CARD_LIST that owns this device.
  if(Owner) {
    scope = Owner->scope();
  }else{ untested();
    scope = &CARD_LIST::card_list;
  }
  assert(scope);
  NODE_MAP* Map = scope->nodes();
  assert(Map);

  NODE* n = Map->new_node(node_name); // not neessarily "new"
  _index = n->user_number();
  assert(_index!=INVALID_NODE);

  n->set_owner(nullptr); // Owner?
}
/*--------------------------------------------------------------------------*/
// free memory. NODES are owned by roots in the union forest, but path
// contraction will make the others point directly to root()->_nnn
// only delete once.
node_t::~node_t()
{
  // clear();
  if(!_nnn){
    _own = false;
  }else if(_own){
    _nnn->purge();
    delete _nnn;
    _nnn = nullptr;
    _own = false;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
/* new_model_node: a mapped new node, produced through model expansion.
 * Not really a model_node, but a node in the device that is made
 * in model expansion.
 * Supposedly equivalent to new_node() then map_subckt_node()
 * but it does it without building a map
 */
void node_t::new_model_node(const std::string& node_name, CARD* Owner)
{
  static NODE* electrical = node_dispatcher["electrical"];
  assert(electrical);
  (void) node_name;
  (void) Owner;
  assert(!_nnn);
  assert(!_own);
  _nnn = electrical;
  _link = nullptr;
  _own = false;
  set_used(); // TODO
  allocate(Owner, true);
}
/*--------------------------------------------------------------------------*/
/* (re)connect a port to an external node making use of index.
 * m: external nodes are in m. usually m == d->scope->nodes.
 * TODO: pass map, and range check..?
 */
void node_t::map_subckt_node(node_t* m, const CARD* d)
{
  if(_link == this){
    // unreachable();
    _link = nullptr;
  }else{
  }
  assert(m);
  if (e_() != INVALID_NODE) {
    m[e_()].connect(*this);
    assert(_link);
    assert(!_nnn);
    _nnn = nullptr;
  }else{
    (void)d; // probably floating. handle elsewhere
  }
}
/*--------------------------------------------------------------------------*/
inline bool is_type(NODE const* n)
{
  bool t = n
        && n->flat_number() == INVALID_NODE
        && n->type_number() != INVALID_NODE;
  return t;
}
/*--------------------------------------------------------------------------*/
static int new_flat_number(NODE* nn, CARD* owner, bool counter_hack)
{
  int f;
  if(counter_hack){
    f = CKT_BASE::_sim->newnode_model();
  }else if(!owner){
    f = CKT_BASE::_sim->newnode_subckt();
  }else if(dynamic_cast<BASE_SUBCKT const*>(owner)){
    f = CKT_BASE::_sim->newnode_subckt();
  }else if(owner == CKT_BASE::_sim){
    f = CKT_BASE::_sim->newnode_user();
  }else{
    f = CKT_BASE::_sim->newnode_model();
  }
  nn->set_flat_number(f);
  return f;
}
/*--------------------------------------------------------------------------*/
// nodes are all the same. only difference is counter
// 0: subckt, module, DEV_SUBCKT "subckt_node"
// 1: top level                  "user_node"
// 3: "model node"
void node_t::allocate(int u /*, CARD* owner*/)
{
  if(u==1) {
    allocate(CKT_BASE::_sim);
  }else if(u==3) {
    // "model node"
    // incomplete(); // obsolete.
    allocate(CKT_BASE::_sim, true);
  }else{
    allocate(nullptr);
  }
}
/*--------------------------------------------------------------------------*/
void node_t::allocate(CARD* owner, int counter_hack)
{
  if(_nnn == &ground_node){
  }else if(is_node() && CKT_BASE::_sim->is_first_expand()) {
    // repeat call.
  }else{
  }
  assert(!dynamic_cast<USER_NODE const*>(_nnn));
  if(is_link()) {
  }else if(!is_node()) {
  }else if(!is_used()) {
  }else if(_nnn->flat_number() != INVALID_NODE) {itested();
    // ground or already allocated.
  }else if(is_type(_nnn)) {
    int flat_number = INVALID_NODE;
    trace4("node_t::allocate new", this, _nnn->short_label(), &root(), flat_number);
    CARD* ni = _nnn->clone();
    auto nn = prechecked_cast<NODE*>(ni);
    assert(nn);
    nn->set_owner(nullptr);
    CARD* dd = nn->deflate();
    if(nn == dd) { untested();
    }else{
      delete nn;
      nn = prechecked_cast<NODE*>(dd);
      assert(nn);
    }
    CARD* owner_ = CKT_BASE::_sim;
    if(!nn->is_digital()) {
      nn->set_owner(owner);
      nn->expand();
      int f = new_flat_number(nn, owner, counter_hack);
      owner_->n_(f-1).clear();
      if (dynamic_cast<MATRIX_NODE const*>(nn)) {
        // continuous.
	owner_->n_(f-1) = nn;
      }else if(dynamic_cast<LOGIC_NODE_BASE const*>(nn)){
	// hybrid or connect
	owner_->n_(f-1) = nn;
      }else{ untested();
      }
    }else if(LOGIC_NODE_BASE* ln = dynamic_cast<LOGIC_NODE_BASE*>(nn)){
      // for some reason logicnodes want to start analog.
      ln->set_mode(moANALOG);
    }else{ untested();
      unreachable();
    }
    set_own(nn);
    if(_index == INVALID_NODE){
    }else{ untested();
    }
    // floating ports must be invalid because of is_connected
    // (revisit later)
    _index = INVALID_NODE;
  }else if(is_node()) { untested();
    // done.
    trace3("node_t::allocate is_node", this, &root(), _nnn->short_label());
  }else if(_link==this) { untested();
    unreachable();
  }else{ untested();
    trace2("node_t::allocate no allocate", _index, owner);
  }
}
/*--------------------------------------------------------------------------*/
void node_t::set_to_ground(CARD* Owner)
{
  assert(!_link || _link == this || is_grounded());
  int idx = _index;
  (void) idx;
  clear();
  assert(!_nnn);
  if(Owner){
    assert(Owner->scope());
    assert(Owner->scope()->nodes());
    NODE_MAP& nodes = *Owner->scope()->nodes();
    if(nodes.size() && nodes[0].is_grounded()){itested();
      // use that, maybe a spice scope?
    }else{
      // there is no ground here. resort to global
      // (don't try to create one, makes no sense.)
      Owner = nullptr;
    }
  }else{
  }
  if(Owner){itested();
    // fallback
    // maybe reached from spice?
    assert(Owner->scope());
    assert(Owner->scope()->nodes());
    new_node("0", Owner);
    assert(_index==0);
    _m = 0;
  }else{
    NODE_MAP& nodes = *CARD_LIST::card_list.nodes();
    // kludge: "0" always exists at top level.
    _link = &nodes["0"]->n_(0);
    // must retain index. connection is in _link...
    assert(_index == idx);
  }
  _m = 0;
  assert(!_nnn | !_link);
}
/*--------------------------------------------------------------------------*/
bool node_t::is_grounded() const
{
  assert(!_nnn | !_link);
  if(_m==0){
    //assert(_nnn == &ground_node);
    return true;
  }else{
    //assert(_nnn != &ground_node);
  }

  if(&root()==this){
    return false;
  }else if(root().is_grounded()){
    return true;
  }else{itested();
    return false;
  }
}
/*--------------------------------------------------------------------------*/
void node_t::clear()
{
  if(!_nnn){
  }else if(_own){
    _nnn->purge();
    delete _nnn;
  }else{
  }
  _own = false;
  _nnn = nullptr;
//  _dir = dir_none;
}
/*--------------------------------------------------------------------------*/
static NODE const* resolve_type(NODE const* upper, NODE const* lower)
{
  NODE const* ret;
  // assert(upper);
  if(!upper && !lower){ untested();
    ret = OPT::default_logic;
  }else if(!upper){
    ret = lower;
  }else if(upper == lower){
    ret = upper;
  }else if(upper && lower && OPT::connect_rules){
    int u = upper->type_number();
    int l = lower->type_number();
    assert(u<OPT::connect_rules->net_nodes());
    assert(l<OPT::connect_rules->net_nodes());
    ret = (&OPT::connect_rules->n_(u))[l].type();
    if(ret){
      trace3("resolve_type", upper->short_label(), lower->short_label(), ret->short_label());
    }else{
      trace2("resolve_type, miss", upper->short_label(), lower->short_label());
    }
  }else if(upper) { untested();
    ret = upper;
  }else{
    unreachable();
  }
  return ret;
}
/*--------------------------------------------------------------------------*/
// callee is an internal node in a subckt.
// arg is a sckt device port
//
// make a connection to a node, usually a subdevice port
// this will have to transport type information,
// negotiate with the lower node, and flag it as used.
// resolve lower node type or place connect module (TODO)
// next steps after connect
// - expand/deflate lower node
// - map to resulting structure
void node_t::connect(node_t& lower)
{
  assert(this != &lower);
  static NODE* electrical = node_dispatcher["electrical"];
  assert(electrical);

  trace3("connect0", this, lower.is_used(), is_used());
  bool used = is_used() || lower.is_used();

  if(!_nnn){
  }else{
  }

  node_t* old_root = find_subset(this); // &root();
  node_t* lower_root = find_subset(&lower);

  NODE const* upper_type = old_root->n_();

  if(is_grounded()){
    upper_type = electrical; // HACK.
  }else{
  }

  NODE const* lower_type = lower_root->n_();
  if(lower_type){
  }else if(upper_type){
    // untyped, propagate the type the caller wants.
    lower_type = lower_root->set_type(upper_type);
  }else{
    // incomplete();
    static NODE* wire = node_dispatcher["wire"];
    assert(wire);
    lower_type = upper_type = wire;
  }

  assert(lower_type);
  assert(lower_type->type_number()!=INVALID_NODE);

  NODE const* new_type = resolve_type(upper_type, lower_type);

  assert(!lower._own);
  if(is_type(_nnn)) {
    assert(!_own);
    // _nnn = nullptr;
  }else if(_nnn){
  }else{
  }

  if(is_type(lower._nnn)) {
    // lower._nnn = nullptr;
    assert(!lower._link);
  }else if(lower._nnn){ untested();
  }else{
  }

  node_t* u;
  {
    node_t* x = lower_root; // find_subset(&lower);
    node_t* y = old_root;

    if(is_type(lower._nnn)) {
    }else if(lower._nnn){ untested();
    }else{
    }

    if(x == y){
      u = x;
    }else if(x->rank() == y->rank()){
      u = set_parent(x, y);
      assert(u == y);
    }else if(x->rank() < y->rank()){
      u = set_parent(x, y);
      assert(u == y);
    }else{
      assert(y->rank() < x->rank());
      if(!is_type(lower._nnn)) {
	u = set_parent(y, x);
      }else{
	y->inc_rank(); // new parent.
	u = set_parent(x, y);
      }
    }
  }

  trace3("connect2", u, this, &lower);
  assert(u);
  node_t& r = *u;

  assert(!_nnn || !_link);

  assert(r._link == &r || !r._link);
  if(r.is_grounded()){
    assert(!r._link);
    assert(!r._nnn || r._nnn == &ground_node);
    r._nnn = &ground_node;
  }else if(used){
    r._link = nullptr;
    r.set_type(new_type);
    r.set_used();
  }else if(!r._nnn){
    assert(!r._link);
    r.set_type(new_type);
  }else{
  }
}
/*--------------------------------------------------------------------------*/
NODE const* node_t::set_type(NODE const* d)
{
//  assert(d);
  assert(!_nnn || !_link);
  assert(_link != this);
  if(!_nnn){
    assert(!_own);
  }else if(_own){ itested();
    delete _nnn;
    _own = false;
  }else{
  }
  _nnn = nullptr;
  _m = INVALID_NODE;

  if(_link){
    // unreachable();
    assert(!_nnn);
    return nullptr;
  }else{
    _link = nullptr;
    _nnn = const_cast<NODE*>(d);
    assert(!_nnn || is_type(_nnn) || _nnn == &ground_node);
    _dir = dir_none;
    _own = false;
    assert(!_link);
    return _nnn;
  }
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
// vim:ts=8:sw=2:noet:

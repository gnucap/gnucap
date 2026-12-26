/*                      -*- C++ -*-
 * Copyright (C) 2001 Albert Davis
 *               2025-2026 Felix Salfelder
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
 * circuit node topology
 */
#ifndef U_NODE_H
#define U_NODE_H
#include "md.h"
/*--------------------------------------------------------------------------*/
class NODE;
class CARD;
/*--------------------------------------------------------------------------*/
enum{
  INVALID_NODE = -1
};
/*--------------------------------------------------------------------------*/
class INTERFACE node_t {
private: // this should eventually fit into 128 bits.
  NODE* _nnn{nullptr};
  mutable node_t* _link{nullptr};
  int _index{INVALID_NODE}; // index in node map
  int _m{INVALID_NODE};	// mapped, after reordering
  bool _own{false}; // indicate that _nnn is ours.
  enum dir_t {
    dir_none = 0,
    dir_in   = 1,
    dir_out  = 2,
    dir_io   = 3
  } _dir{dir_none};
private: // treee stuff.
  bool is_node()const;
  bool is_link()const;
  bool is_root()const;
private: // debugging. not yet
  node_t&       root();
  node_t const& root()const {
    return const_cast<node_t*>(this)->root();
  }
private:
  node_t*       link() { assert(!_nnn || !_link); return _link; }
  node_t const* link()const { untested();return _link;}
private: // union find
  int rank()const {if(_m == 0 && _nnn){return 2;} else{ return !!_nnn;}} // TODO: hierarchy.
  int inc_rank()const {return 0;} // TODO
  friend node_t* root(node_t const*);
  friend int     rank(node_t const*);
  friend int     inc_rank(node_t*);
  friend bool    has_parent(node_t*n) {return parent(n);}
  friend node_t* parent(node_t*);
  friend node_t* set_parent(node_t* n, node_t* p);
public: // topology
  void set_input(){ _dir = dir_t(_dir | dir_in); }
  void set_output(){ _dir = dir_t(_dir | dir_out); }
  void set_dir(node_t const& o) { itested(); _dir = o._dir; }
  void set_used(){ if(!is_used()){ set_input();}else{} }
  bool is_port()const {untested(); return _dir == dir_none; }
  bool is_used()const { return _dir != dir_none; }
  bool is_input()const {return _dir & dir_in; }
  bool is_output()const {return _dir & dir_out; }
  bool is_inout()const {return _dir == dir_none || _dir == dir_io; }
public:
  void allocate(CARD* owner, int counter_hack=0);
  void allocate(int u=0); // obsolete
  NODE const* set_type(NODE const*);
public: // BUG
  void clear();
private:
  static bool node_is_valid(int i);
  static int  to_internal(int n);
public:
  int	      m_()const	{return _m;}

  bool is_valid() const { untested();
    return _link || _nnn;
  }

  int	      e_()const {return _index;}
  NODE const* n_()const {return _nnn;}

protected: // raw access.
  NODE*       n_()      {return _nnn;}

public: // misc
  std::string short_label()const;
  void	set_to_ground(CARD* Owner);
  void	new_node(const std::string&, const CARD*);
  void	new_model_node(const std::string& n, CARD* d);
  void	map_subckt_node(node_t* map_array, const CARD* d);
  bool	is_grounded()const;
  bool	is_connected()const { return _nnn || _link || e_()!=INVALID_NODE; }
  bool	is_short_to(node_t const& n)const {return &root() == &n.root();}

  node_t&     map();

  explicit    node_t(int i=INVALID_NODE) : _index(i) {};
	      node_t(const node_t&);
	      node_t(node_t&);
	      node_t(node_t&&);
  explicit    node_t(NODE*);
	      ~node_t();

private: // raw data access (lvalues, slow)
  NODE&	data()const;

public:
  //LOGIC_NODE&	    operator*()const	{untested();return data();}
  const NODE* operator->()const	{return &data();}
  NODE*       operator->()	{return &data();}
  const NODE* type()const       { return &data();}
  operator bool()const {return _nnn;}

  node_t& operator=(node_t& p);
  node_t& operator=(const node_t& p);
  node_t& operator=(node_t&& p);
  node_t& operator=(NODE* p);

  bool operator==(const node_t& p)const { return _link==p._link && _nnn==p._nnn && _m==p._m;}

private:
public: // top level kludge. u_sim_data.cc line 457
        // & used in set_parent.
  node_t& link_to(node_t* nn);
private:
  node_t& set_own(NODE* p);
  void connect(node_t&);

public: // slow, avoid.
  double      v0()const; // used in modelgen probes, still
  COMPLEX     vac()const;
  double&     i();
  // COMPLEX&    iac();
};
/*--------------------------------------------------------------------------*/
inline bool node_t::is_node() const
{
  assert(!_nnn || !_link);
  return _nnn; //  || _link == this;
}
/*--------------------------------------------------------------------------*/
inline bool node_t::is_link() const
{
  assert(!_nnn || !_link);
  return _link;
}
/*--------------------------------------------------------------------------*/
inline bool node_t::is_root() const
{ untested();
  assert(!_nnn || !_link);
  if(is_node()){ untested();
    return true;
  }else if(is_link()) { untested();
    return link() == this;
  }else{ untested();
    return false;
  }
}
/*--------------------------------------------------------------------------*/
inline node_t& node_t::root()
{
  assert(!_nnn || !_link);
 // call find_subset?
  node_t* r = this;
  while (r->is_link() && r->link() != r) {
    r = r->link();
  }
  return *r;
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
/* set parent of n to p, return new parent
 */
inline node_t* set_parent(node_t* n, node_t* p)
{
  assert(n);
  assert(p);
  n->link_to(p);
  return p;
}
/*--------------------------------------------------------------------------*/
inline node_t* parent(node_t* n)
{
  assert(n);
  return n->link();
}
/*--------------------------------------------------------------------------*/
inline int rank(node_t const* n)
{
  assert(n);
  return n->rank();
}
/*--------------------------------------------------------------------------*/
inline int inc_rank(node_t* n)
{
  assert(n);
  return n->inc_rank();
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
#endif
// vim:ts=8:sw=2:noet:

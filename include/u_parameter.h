/*$Id: u_parameter.h  $ -*- C++ -*-
 * Copyright (C) 2005 Albert Davis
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
 * A class for parameterized values
 * Used for spice compatible .param statements
 * and passing arguments to models and subcircuits
 */
//testing=script 2014.11.25
#ifndef U_PARAMETER_H
#define U_PARAMETER_H
#include "u_opt.h"
#include "io_.h"
#include "m_expression.h"
#include "m_base_vams.h"
/*--------------------------------------------------------------------------*/
class LANGUAGE;
/*--------------------------------------------------------------------------*/
class Exception_Clash : public Exception{
public:
  explicit Exception_Clash(std::string const& what) :
    Exception(what) {}
};
/*--------------------------------------------------------------------------*/
class PARA_BASE {
protected:
  std::string _s;
  
public:
  explicit PARA_BASE( ): _s(){}
  explicit PARA_BASE(const PARA_BASE& p): _s(p._s) {}
  explicit PARA_BASE(const std::string s): _s(s){untested();}
  virtual ~PARA_BASE(){}
  virtual PARA_BASE* clone()const = 0;
  virtual PARA_BASE* pclone(void*)const = 0;
  virtual bool operator==(const PARA_BASE& p) const = 0;
  // bool operator<(const PARA_BASE& p) const {untested(); return _s < p._s;}
  virtual int compare(const PARA_BASE& p) const { return _s.compare(p._s);}

	  bool	has_hard_value()const {return (_s != "");}
  virtual bool	has_good_value()const = 0;
          bool  is_constant()const    {itested(); return (_s == "#");}
  virtual bool  is_given()const       {untested(); return (_s != "");}
  void	print(OMSTREAM& o)const       { o << string();}

  virtual void	parse(CS& cmd) = 0;
  virtual PARA_BASE& operator=(const std::string& s) = 0;
  virtual PARA_BASE& operator=(Base const*) = 0;
  virtual std::string string()const = 0;

  virtual Base const* e_val_(const Base* def, const PARAM_LIST* scope, int recursion=0)const = 0;
  virtual Base const* value()const = 0;
};
/*--------------------------------------------------------------------------*/
// essentially map PARAMETER<double> PARAMETER<int>     PARAMETER<bool>
//              to PARAMETER<Float>  PARAMETER<Integer> PARAMETER<Integer>
// handle comparison with NOT_INPUT. only meant to work with doubles.
// for backwards compatibility only
template<class T>
struct data_type {
  typedef T value_type;
  bool is_input(T)const { itested(); return true; }
};
template<>
struct data_type<double> {
  typedef Float value_type;
  bool is_input(double const& x)const { return x != NOT_INPUT; }
};
template<>
struct data_type<int> {
  typedef Integer value_type;
  bool is_input(int)const { return true; }
};
template<>
struct data_type<bool> {
  typedef Integer value_type;
  bool is_input(bool)const {unreachable(); untested(); return true; }
};
/*--------------------------------------------------------------------------*/
template <class T>
class PARAMETER : public PARA_BASE {
  typedef typename data_type<T>::value_type value_type;
  mutable value_type _v;
public:
  explicit PARAMETER() : PARA_BASE(), _v(Base::_NOT_INPUT) {}
	   PARAMETER(const PARAMETER<T>& p) : PARA_BASE(p), _v(p._v) {}
  explicit PARAMETER(T v) :PARA_BASE(), _v(v) {}
  //explicit PARAMETER(T v, const std::string& s) :_v(v), _s(s) {untested();}
  ~PARAMETER() {}
  PARAMETER* clone()const override{ untested();
    return new PARAMETER(*this);
  }
  PARAMETER* pclone(void* p)const override{
    assert(sizeof(PARAMETER) <= sizeof(PARAMETER<double>));
    return new(p) PARAMETER(*this);
  }
  
  bool	has_good_value()const override {return !_v.is_NA();}
  //bool has_soft_value()const {untested(); return (has_good_value() && !has_hard_value());}

  operator T()const {return _v;}
  T e_val(const T& def, const PARAM_LIST*, int recurse=0)const;
  Base const* value()const override { return &_v;}
  void	parse(CS& cmd) override;

  std::string string()const override{
    if (_s == "#") {
      return to_string(_v);
    }else if (_s == "") {
      return "NA(" + to_string(_v) + ")";
    }else{
      return _s;
    }
  }
  void	set_default(const T& v)		{_v = v; _s = "";}
  void	set_fixed(const T& v)		{ untested();_v = v; _s = "#";}
  PARAMETER& operator=(Base const* v) override {
    if(v){
      value_type* x = _v.assign(v);
      assert(x);
      _v = *x;
      _s = "#";
      delete x;
    }else{ itested();
      _v = value_type();
      _s = "NA";
    }
    return *this;
  }
  void	operator=(const PARAMETER& p)	{_v = p._v; _s = p._s;}
  void	operator=(const T& v)		{_v = v; _s = "#";} // !
  //void	operator=(const std::string& s)	{untested();_s = s;}

  PARAMETER& operator=(const std::string& s)override {
    if (!s.size()) {
      _s = "";
    }else if (s == "NA") {
      _s = "";
    }else if (s.size() && _s.size()) {
      throw Exception_Clash("already set");
    }else{
      _s = s;
    }
    return *this;
  }
  bool  operator==(const PARAMETER& b)const {
    PARAMETER const* p = &b;
    return (p && _v == p->_v  &&  _s == p->_s);
  }
  bool  operator==(const PARA_BASE& b)const override {
    PARAMETER const* p = dynamic_cast<PARAMETER const*>(&b);
    return (p && _v == p->_v  &&  _s == p->_s);
  }
  int compare(const PARA_BASE& b)const override {
    PARAMETER const* p = prechecked_cast<PARAMETER const*>(&b);
    assert(p);
    if(int c = _v.compare(p->_v)) {
      return c;
    }else{
      return PARA_BASE::compare(b);
    }
  }
  bool  operator==(const T& v)const {
    if (data_type<T>().is_input(v)) {
      return _v == v;
    }else{
      // deal with PARAMETER<double> x; "x == NOT_INPUT".
      return (_v.is_NA() || !has_hard_value());
    }
  }
  //bool	operator!=(const PARAMETER& p)const {untested();
  //  return !(*this == p);
  //}
  //bool	operator!=(const T& v)const {untested();
  //  return !(*this == v);
  //}
protected:
  // virtual value_type not_input()const { untested(); return value_type().not_input(); }
  Base const* e_val_(const Base* def, const PARAM_LIST* scope, int recursion=0)const override;
  friend class PARAM_INSTANCE;
private:
  T lookup_solve(const T& def, const PARAM_LIST* scope)const;
}; // PARAMETER
/*--------------------------------------------------------------------------*/
/* non-class interface, so non-paramaters can have same syntax */
/* It is needed by the model compiler */
#if 0
inline bool operator==(const PARAMETER<int>& p, double v)
{untested();
  if (v != NOT_INPUT) {untested();
    return p.operator==(static_cast<int>(v));
  }else{untested();
    return (!(p.has_value()));
  }
}
#endif

inline bool has_hard_value(const PARA_BASE& p)
{
  return p.has_hard_value();
}

inline bool has_good_value(const PARA_BASE& p)
{
  return p.has_good_value();
}

#if 0
template <class T>
bool has_soft_value(const PARA_BASE& p)
{untested();
  return p.has_soft_value();
}
#endif

template <class T>
bool has_nz_value(const T& p)
{ untested();
  assert (!has_good_value(p) || p.value());
  return (has_good_value(p) && !(p == 0));
}

template <class T>
bool has_nz_value(const PARAMETER<T>& p)
{
  assert (!has_good_value(p) || p.value());
  typedef typename data_type<T>::value_type value_type;
  return (has_good_value(p) && !(p == value_type(0)));
}

template <class T>
void set_default(PARAMETER<T>* p, const T& v)
{
  assert(p);
  p->set_default(v);
}

template <class T>
void set_default(T* p, const T& v)
{
  assert(p);
  *p = v;
}

template <class T>
void e_val(PARAMETER<T>* p, const PARAMETER<T>& def, const PARAM_LIST* scope)
{itested();
  assert(p);
  p->e_val(def, scope);
}

template <class T>
void e_val(PARAMETER<T>* p, const T& def, const PARAM_LIST* scope)
{
  assert(p);
  p->e_val(def, scope);
}

#if 0
template <class T>
void e_val(T* p, const T& def, const CARD_LIST*)
{untested();
  assert(p);
  if (*p == NOT_INPUT) {untested();
    *p = def;
  }else{untested();
  }
}
#endif
/*--------------------------------------------------------------------------*/
// envelope for PARAMETER<T>
class PARAM_INSTANCE {
private:
  // PARAM_ANY: act as untyped parameter, carry expression
  class PARAM_ANY : public PARA_BASE {
    mutable Base* _v{nullptr};
  public:
    explicit PARAM_ANY() : PARA_BASE() {}
    explicit PARAM_ANY(PARAM_ANY const&p) : PARA_BASE(p) {}
    ~PARAM_ANY() { delete _v; _v=nullptr; }
    PARA_BASE* clone()const override { untested();unreachable(); return NULL;}
    PARA_BASE* pclone(void* p)const override { return new(p) PARAM_ANY(*this);}
    bool operator==(const PARA_BASE& x)const override { return _s == x.string(); }
    bool has_good_value()const override { untested();unreachable(); return false;}
    void parse(CS&)override { untested();unreachable();}
    PARAM_ANY& operator=(const std::string& s)override { _s = s; return *this;}
    PARAM_ANY& operator=(const Base*)override { untested();unreachable(); return *this;}
    std::string string()const override{ return _s;}
    Base const* value()const override{return nullptr;}
    Base const* e_val_(const Base* def, const PARAM_LIST* scope, int)const override;
  private:
    void lookup_solve(const PARAM_LIST* scope)const;
  };
  char _mem[sizeof(PARAMETER<double>)]{'\0'}; // biggest allowed type...
private:
  PARA_BASE const* base()const { return reinterpret_cast<PARA_BASE const*>(&_mem);}
  PARA_BASE* base() { return reinterpret_cast<PARA_BASE*>(&_mem);}
public:
  explicit PARAM_INSTANCE() {
    new(&_mem) PARAM_ANY();
  }
  /*explicit*/ PARAM_INSTANCE(PARAM_INSTANCE const& p) {
    p.base()->pclone(&_mem);
    assert(p.string() == string());
    assert(operator==(p));
    assert(p.operator==(*this));
  }
  ~PARAM_INSTANCE() {
    base()->~PARA_BASE();
  }

public:
  bool operator==(PARAM_INSTANCE const& p)const {
    return (*base()) == (*p.base());
  }
  int compare(PARAM_INSTANCE const& p)const;
  PARAM_INSTANCE& operator=(PARAM_INSTANCE const&p) {
    base()->~PARA_BASE();
    p.base()->pclone(&_mem);
    return *this;
  }
 // PARAM_INSTANCE& operator=(Base const&b) { untested();
 //   assert(base());
 //   *base() = &b;
 //   return *this;
 // }
  PARAM_INSTANCE& operator=(std::string const& s) {
#if 0
    // BUG. why double?
    auto p = new(&_mem) PARAMETER<double>();
    *p = s;
#else
    assert(base());
    *base() = s;
#endif
    return *this;
  }
  PARAM_INSTANCE& operator=(PARA_BASE const& p) {
    base()->~PARA_BASE();
    p.pclone(&_mem);
    return *this;
  }
  void set_fixed(Base const* v) {
    if(dynamic_cast<PARAM_ANY*>(base())) {itested();
      // BUG?
      if(dynamic_cast<Float const*>(v)){itested();
	*this = PARAMETER<Float>();
	*base() = v;
      }else if(dynamic_cast<Integer const*>(v)){ itested();
	*this = PARAMETER<Integer>();
	*base() = v;
      }else{itested();
	incomplete();
      }
    }else if(dynamic_cast<PARA_BASE*>(base())) {
      *base() = v;
    }else{ untested();
      *base() = v;
    }
  }
  PARAM_INSTANCE& operator=(double const& p) = delete;
public:
  Base const* value()const { return base()->value();}
  std::string const string() const{
    assert(base());
    return base()->string();
  }
  bool exists() const{
    assert(base());
    if(dynamic_cast<PARAM_ANY const*>(base())){
      return false;
    }else{
      return true;
    }
  }
  bool has_hard_value() const{
    assert(base());
    return base()->has_hard_value();
  }
  Base const* e_val(Base const* def, const PARAM_LIST* scope)const;
  double e_val(int def, const PARAM_LIST* scope)const{itested();
    return e_val(double(def), scope);
  }
  double e_val(double def, const PARAM_LIST* scope)const{itested();
    Float d(def);
    Base const* v = e_val(&d, scope);
    Float* x = d.assign(v);
    double ret;
    if(x){ itested();
      ret = *x;
    }else{ untested();
      ret = ::NOT_INPUT;
    }
    return ret;
  }
  operator double() const{
    // still used in Gnucsator.
    Base const* v = base()->value();
    if(auto f = dynamic_cast<Float const*>(v)){ itested();
      return *f;
    }else{
      return NOT_VALID;
    }
  }
  void parse(CS& cmd) {
    base()->parse(cmd);
  }
 //  operator PARAMETER<double> const&()const { untested();
 //    if(auto d = dynamic_cast<PARAMETER<double> const*>(_data.base())){ untested();
 //      return *d;
 //    }else{ untested();
 //      throw Exception("not a double");
 //    }
 //  }
  PARA_BASE const* operator->()const {return base();}
  PARA_BASE const* operator*()const {return base();}
}; // PARAM_INSTANCE
/*--------------------------------------------------------------------------*/
class INTERFACE PARAM_LIST {
private:
  typedef std::pair<std::string, PARAM_INSTANCE> value_type;
  typedef std::vector<value_type> vector;
  typedef std::map<std::string, int> map; // BUG: dup key
public:
  class const_iterator{
    map::const_iterator _i;
    PARAM_LIST const* _ctx{nullptr};
  public:
    const_iterator() = default;
    const_iterator(const_iterator const& x) = default;
    const_iterator(map::const_iterator const& x, PARAM_LIST const& c) : _i(x), _ctx(&c) {}
    bool operator!=(const_iterator const& p)const {return _i!=p._i;}
    bool operator==(const_iterator const& p)const {return _i==p._i;}
    const_iterator& operator++(){itested();++_i; return *this;}
    std::string const& name(){ itested();
      assert(_ctx);
      assert(_i->second);
      assert(_i->second<=int(_ctx->_pv.size()));
      return _ctx->_pv[_i->second-1].first;
    }
    PARAM_INSTANCE const& ref(){
      assert(_ctx);
      assert(_i->second);
      assert(_i->second<=int(_ctx->_pv.size()));
      return _ctx->_pv[_i->second-1].second;
    }
  };
  class iterator{
    map::iterator _i;
    PARAM_LIST* _ctx{nullptr};
  public:
    iterator() = default;
    iterator(iterator const& x) = default;
    iterator(map::iterator const& x, PARAM_LIST& c) : _i(x), _ctx(&c) {itested();}
  public:
    bool operator!=(iterator const& p)const {itested();return _i!=p._i;}
    bool operator==(iterator const& p)const {itested();return _i==p._i;}
    iterator& operator++(){ untested();++_i; return *this;}
    PARAM_INSTANCE& operator*(){ untested();assert(_ctx); return _ctx->_pv[_i->second-1].second;}
  };
private:
  vector _pv;
  map _pi;
  PARAM_LIST const* _try_again; // if you don't find it, also look here
  bool _is_verilog{false};
public:
  explicit PARAM_LIST() :_try_again(nullptr) {}
  explicit PARAM_LIST(const PARAM_LIST& p) : _try_again(p._try_again) { assign(p);}
  //explicit PARAM_LIST(PARAM_LIST* ta) :_try_again(ta) {untested();}
  ~PARAM_LIST() {}
  PARAM_LIST& operator=(const PARAM_LIST& p) {itested(); assign(p); return *this;}
  void	parse(CS& cmd);
  void	print(OMSTREAM&, LANGUAGE*)const;
  
  int size()const {assert(_pv.size()==_pi.size()); return int(_pi.size());}
  //bool is_empty()const {untested();return _pi.empty();}
  bool	 is_printable(int)const;
  std::string name(int)const;
  std::string value(int)const;
  bool	 is_verilog()const {return _is_verilog;}

  void	eval_copy(PARAM_LIST const&, const PARAM_LIST*);
  bool  operator==(const PARAM_LIST& p)const{return _pv==p._pv && _pi == p._pi;}
  int	compare(const PARAM_LIST& p)const;
  const PARAM_INSTANCE& deep_lookup(std::string)const;
  const PARAM_INSTANCE& operator[](std::string i)const {return deep_lookup(i);}
  const PARAM_INSTANCE& operator[](int i)const {return _pv[i].second;}
  // PARAM_INSTANCE& operator[](int i) {untested(); return _pv[i].second;}
  void set(std::string, const double&);
  int  set(std::string, const std::string&);
  void set(std::string, const PARAM_INSTANCE&);
  void set_try_again(PARAM_LIST const* t) {_try_again = t;}
#ifndef NDEBUG
  bool is_try_again(PARAM_LIST const* t)const {return _try_again == t;}
#endif
  void set_verilog(bool x=true) {_is_verilog = x;}

  iterator begin() { untested();return iterator(_pi.begin(), *this);}
  iterator end() {itested();return iterator(_pi.end(), *this);}
  iterator find(std::string const& k) {itested(); return iterator(_pi.find(k), *this); }
  const_iterator begin()const {itested(); return const_iterator(_pi.begin(), *this);}
  const_iterator end()const { return const_iterator(_pi.end(), *this);}
  const_iterator find(std::string const& k) const { return const_iterator(_pi.find(k), *this); }
private:
  PARAM_INSTANCE& ref(std::string const&);
  PARAM_INSTANCE& at(std::string const&);
  void assign(const PARAM_LIST& p) {
    _pi = p._pi;
    _pv = p._pv;
    _is_verilog = p._is_verilog;
    assert(operator==(p));
    assert(p.operator==(*this));
  }
public: // hsp access
  void set_mfactor(double);
  void set_scalefactor(double);
  void set_temperature(double);
  double mfactor()const;
  double scalefactor()const;
  double temperature()const;
};
/*--------------------------------------------------------------------------*/
template <>
inline bool PARAMETER<bool>::lookup_solve(const bool&, const PARAM_LIST*)const
{
  CS cmd(CS::_STRING, _s);
  return cmd.ctob();
}
/*--------------------------------------------------------------------------*/
template <class T>
T get(Base const* t)
{
  auto f = prechecked_cast<T const*>(t);
  assert(f);
  return *f;
}

// template <>
// inline Float get<Float>(Base const* t)
// { untested();
//   auto f = prechecked_cast<Float const*>(t);
//   assert(f);
//   return *f;
// }

template <>
inline double get<double>(Base const* t)
{
  auto f = prechecked_cast<Float const*>(t);
  assert(f);
  return f->value();
}
// template <>
// inline Integer get<Integer>(Base const* t)
// { untested();
//   auto f = prechecked_cast<Integer const*>(t);
//   assert(f);
//   return *f;
// }
template <>
inline int get<int>(Base const* t)
{
  auto f = prechecked_cast<Integer const*>(t);
  assert(f);
  return f->value();
}
template <>
inline bool get<bool>(Base const* t)
{
  auto f = prechecked_cast<Integer const*>(t);
  assert(f);
  return f->value();
}
/*--------------------------------------------------------------------------*/
template <class T>
inline T PARAMETER<T>::lookup_solve(const T& Def, const PARAM_LIST* scope)const
{
  CS cmd(CS::_STRING, _s);
  Expression e(cmd);
  Expression reduced(e, scope);
  value_type def(Def);

 // T v = T(reduced.eval());
  value_type const* v = def.assign(reduced.value());
  if(v && v->is_NA()) { untested();
    delete v;
    v = nullptr;
  }else{
  }

  if (v) {
    trace2("los0a", _s, v);
    value_type ret = *v;
    delete v;
    return ret;
  }else if(scope) {
    trace2("los0b", _s, v);
    Base const* b = scope->deep_lookup(_s).e_val(nullptr, scope);
    T ret;
    if(b){
      ret = get<T>(b);
    }else{
      int lvl = (_s[0] == '$')?bNOERROR:bWARNING;
      error(lvl, "parameter " + _s +  " not specified, using default\n");
      ret = def;
    }
    trace3("los1", _s, v, ret);
    return ret;
  }else{ untested();
    // no scope. silently accept default
    return def;
  }
}
/*--------------------------------------------------------------------------*/
#if 0
template <class T>
inline T PARAMETER<T>::lookup_solve(const T& def, const CARD_LIST* scope)const
{untested();
  const PARAM_LIST* pl = scope->params();
  return T(pl->deep_lookup(_s).e_val(def, scope));
}
#endif
/*--------------------------------------------------------------------------*/
template <class T>
T PARAMETER<T>::e_val(const T& Def, const PARAM_LIST* scope, int recurse)const
{
  trace2("e_val", Def, typeid(T).name());
  value_type def = Def;
  Base const* t = e_val_(&def, scope, recurse);
  return get<T>(t);
}
/*--------------------------------------------------------------------------*/
template <class T>
Base const* PARAMETER<T>::e_val_(const Base* Def, const PARAM_LIST* scope, int recurse)const
{
  trace3("PARAMETER<T>::e_val_", typeid(T).name(), _v, _s);
  if(scope) {
  }else{ untested();
  }

  auto d = dynamic_cast<value_type const*>(Def);

  value_type def(Base::_NOT_INPUT);
  if(d){
    def = *d;
  }else{
  }

  if (recurse) {
  }else{
  }

  if (_s == "") {
    // blank string means to use default value
    _v = def;
    if (recurse) { untested();
      // error(bWARNING, "parameter " + _s +  " not specified, using default\n");
    }else{
    }
  }else if (_s != "#") {
    // anything else means look up the value
    _v = lookup_solve(def, scope);
    if (_v.is_NA()) {
      //BUG// needs to show scope
      //BUG// it is likely to have a numeric overflow resulting from the bad value
      int lvl = (_s[0] == '$')?bNOERROR:bDANGER;
      error(lvl, "parameter " + _s + " value is \"NOT_INPUT\"\n");
      // throw Exception(": " + _s + " value is \"NOT_INPUT\"\n");
    }else{
    }
  }else{
    // start with # means we have a final value
  }
  return &_v;
}
/*--------------------------------------------------------------------------*/
template <>
inline void PARAMETER<bool>::parse(CS& cmd) 
{
  bool new_val;
  cmd >> new_val;
  if (cmd) {
    _v = new_val;
    _s = "#";
  }else{untested();
    std::string name;
    //cmd >> name;
    name = cmd.ctos(",=();", "'{\"", "'}\"");
    if (cmd) {untested();
      if (name == "NA") {untested();
	_s = "";
      }else{untested();
	_s = name;
      }
    }else{untested();
    }
  }
  if (!cmd) {untested();
    _v = true;
    _s = "#";
  }else{
  }
}
/*--------------------------------------------------------------------------*/
template <class T>
inline void PARAMETER<T>::parse(CS& cmd) 
{
  value_type new_val;
  cmd >> new_val;
  if (cmd) {
    _v = new_val;
    _s = "#";
  }else{
    std::string name;
    //cmd >> name;
    trace1("PPARSE0", cmd.tail());
    name = cmd.ctos(",=();", "'{\"", "'}\"");
    trace2("PPARSE1", name, cmd.tail());
    if (cmd) {
      if (cmd.match1('(')) {
	_s = name + '(' + cmd.ctos("", "(", ")") + ')';
      }else{
	_s = name;
      }
      if (name == "NA") {itested();
        _s = "";
      }else{
      }
    }else{
    }
  }
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
INTERFACE bool Get(CS& cmd, const std::string& key, PARAMETER<bool>* val);
INTERFACE bool Get(CS& cmd, const std::string& key, PARAMETER<int>* val);
/*--------------------------------------------------------------------------*/
template <class T>
inline OMSTREAM& operator<<(OMSTREAM& o, const PARAMETER<T> p)
{
  p.print(o);
  return o;
}
/*--------------------------------------------------------------------------*/
inline OMSTREAM& operator<<(OMSTREAM& o, PARAM_INSTANCE const& p)
{
  trace3("PI << ", p.string(), p.operator->(), &p);
  p->print(o);
  return o;
}
/*--------------------------------------------------------------------------*/
template <class T>
bool Get(CS& cmd, const std::string& key, PARAMETER<T>* val)
{
  if (cmd.umatch(key + " {=}")) {
    val->parse(cmd);
    return true;
  }else{
    return false;
  }
}
/*--------------------------------------------------------------------------*/
template <class T>
bool Get(CS& cmd, const std::string& key, PARAM_INSTANCE* val)
{ untested();
  if (cmd.umatch(key + " {=}")) { untested();
    val->parse(cmd);
    return true;
  }else{ untested();
    return false;
  }
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
#endif
// vim:ts=8:sw=2:noet:

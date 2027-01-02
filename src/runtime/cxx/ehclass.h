#ifndef KL2_RUNTIME_EH_CLASS_H
#define KL2_RUNTIME_EH_CLASS_H

/* GCC 2.95 refers to the external vtables and deleting destructors in
 * each throw expression. 0x31BC0C and 0x31BC8C select the derived tables,
 * and 0x31BC38 and 0x31BCB8 both restore the base table at 0x3F5168. */
#pragma interface

class exception {
public:
    virtual ~exception() {}
    virtual const char *what() const;
};

class bad_exception : public exception {
public:
    virtual ~bad_exception() {}
};

class bad_cast : public exception {
public:
    virtual ~bad_cast() {}
};

class bad_typeid : public exception {
public:
    virtual ~bad_typeid() {}
};

/* The ABI entry points also receive objects as a bare vptr. */
struct Exception {
    const void *vtable;
};

#endif

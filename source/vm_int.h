// Interne a la VM (vm.c <-> interp.c)
#pragma once
#define P(x) ((void*)(uintptr_t)(x))
#define W(x) ((u32)(uintptr_t)(x))
#define UTF(i) ((const char*)P(c->cp[i]))
JString *literal(const char *s);
Arr *arr_of(Class *k, int n);
Method *lookup(Class *k, const char *name, const char *desc);
Class *arr_class(Class *e);
Class *res_class(Class *c, int i);
Method *res_method(Class *c, int i);
Field *res_field(Class *c, int i);
void thread_die(VThread *t);
void interp(VThread *t);
void interp_reset(void);
void interp_fuse(Class *c, u8 *code, u32 n);

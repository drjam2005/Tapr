#include "../../include/plug/plug.h"

#include <stdio.h>
#include <dlfcn.h>
#include <stdlib.h>


#ifndef RELEASE
#define SYM(plug, sym) \
	plug->sym = dlsym(plug->handle, #sym); \
	if(plug->sym == NULL) { \
		fprintf(stderr, "dlsym: %s\n", dlerror()); \
		return false; \
	}
#else
#define SYM(plug, sym) plug->sym = sym
#endif

bool plug_reload(Plug* plug) {
#ifndef RELEASE
	if(plug->handle)
		dlclose(plug->handle);

	plug->handle = dlopen("./build/libplug.so", RTLD_NOW);
	if(plug->handle == NULL) {
		fprintf(stderr, "dlopen: %s\n", dlerror());
		return false;
	}
#endif
	SYM(plug, plug_init);
	SYM(plug, plug_update);
	SYM(plug, plug_render);
	SYM(plug, plug_pre_reload);
	SYM(plug, plug_post_reload);
	return true;
}

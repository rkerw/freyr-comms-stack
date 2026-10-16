#include "csp_posix_helper.h"

#include <csp/csp.h>
#include <csp/csp_debug.h>


// Original CSP code
// #include <pthread.h>
//
// int csp_pthread_create(void * (*routine)(void *)) {
//
// 	pthread_attr_t attributes;
// 	pthread_t handle;
// 	int ret;
//
// 	if (pthread_attr_init(&attributes) != 0) {
// 		return CSP_ERR_NOMEM;
// 	}
// 	/* no need to join with thread to free its resources */
// 	pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
//
// 	ret = pthread_create(&handle, &attributes, routine, NULL);
// 	pthread_attr_destroy(&attributes);
//
// 	if (ret != 0) {
// 		return ret;
// 	}
//
// 	return CSP_ERR_NONE;
// }


static void router_task(void * p1, void * p2, void * p3) {

	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	/* Here there be routing */
	while (1) {
		csp_route_work();
	}
}

K_THREAD_DEFINE(p_router_thread, 256,
				router_task, NULL, NULL, NULL,
				0, 0, K_TICKS_FOREVER);

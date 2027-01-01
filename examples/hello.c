/* SPDX-License-Identifier: GPL-2.0-only */
#include <stdio.h>
#include <pthread.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
static int ev;
static void *kick(void *p) { uint64_t one = 1; usleep(20000); if (write(ev, &one, 8) != 8) perror("write"); return p; }
int main(void)
{
	struct epoll_event e = { .events = EPOLLIN }, got = { 0 }; pthread_t t; int ep = epoll_create1(0);
	ev = eventfd(0, 0); epoll_ctl(ep, EPOLL_CTL_ADD, ev, &e);
	int r = pthread_create(&t, NULL, kick, NULL); int n = epoll_wait(ep, &got, 1, 1000);
	if (!r) pthread_join(t, NULL);
	printf("C app: thread %s, epoll events %d, float %.3f\n", r ? "FAILED" : "ok", n, 355.0 / 113);
	return 0;
}

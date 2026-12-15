#include "ft_traceroute.h"

#ifdef FT_BONUS
void get_hostname(const struct sockaddr_in *addr, char *hostname, size_t len, const char *ip_str) {
	int ret;

	ret = getnameinfo((const struct sockaddr *)addr, (socklen_t)sizeof(*addr), hostname,
	                  (socklen_t)len, NULL, 0, 0);

	if (ret != 0 || strcmp(hostname, ip_str) == 0) {
		snprintf(hostname, len, "%s", ip_str);
	}
}
#endif

/* Prints the address of a hop, with the single space that separates it from what precedes. */
static void print_address(const struct sockaddr_in *addr, const char *ip_str, t_names_mode names) {
	(void)addr; /* only the bonus build looks names up */
	if (names == NAMES_HIDDEN) {
		printf(" %s", ip_str);
#ifdef FT_BONUS
	} else if (names == NAMES_LOOKUP) {
		char hostname[NI_MAXHOST];

		get_hostname(addr, hostname, sizeof(hostname), ip_str);
		printf(" %s (%s)", hostname, ip_str);
#endif
	} else {
		printf(" %s (%s)", ip_str, ip_str);
	}
}

/* Prints the line of one finished hop. All the measuring is done by now, so the
 * (possibly slow) hostname lookups cannot change any RTT.
 * Same layout as real traceroute: every item brings its own leading spaces, one before a
 * star or an address, two before an RTT. */
void print_hop(int ttl, const t_probe *probes, int nprobes, t_names_mode names) {
	char last_ip[INET_ADDRSTRLEN] = {0};

	printf("%2d ", ttl);
	for (int i = 0; i < nprobes; i++) {
		const t_probe *probe = &probes[i];
		char ip_str[INET_ADDRSTRLEN];
		char marker[16];

		if (!probe->replied) {
			printf(" *");
			continue;
		}
		inet_ntop(AF_INET, &probe->from.sin_addr, ip_str, sizeof(ip_str));
		if (strcmp(ip_str, last_ip) != 0) {
			print_address(&probe->from, ip_str, names);
			ft_strcpy(last_ip, ip_str);
		}
		format_marker(probe->icmp_type, probe->icmp_code, marker, sizeof(marker));
		printf("  %.3f ms%s", probe->rtt, marker);
	}
	printf("\n");
	fflush(stdout);
}

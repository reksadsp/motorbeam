/*
 * dns_server.h
 *
 *  Created on: Dec 19, 2023
 *      Author: flori
 */

#ifndef COMPONENTS_NETWORK_INCLUDE_DNS_SERVICE_H_
#define COMPONENTS_NETWORK_INCLUDE_DNS_SERVICE_H_

#include <mdns.h>

void start_mdns_service() {
	//initialize mDNS service
	esp_err_t err = mdns_init();
	if (err) {
		printf("MDNS Init failed: %d\n", err);
		return;
	}

	//set hostname
	mdns_hostname_set("drumbeam");
	//set default instance
	mdns_instance_name_set("Drumbeam");
}

#endif /* COMPONENTS_NETWORK_INCLUDE_DNS_SERVICE_H_ */

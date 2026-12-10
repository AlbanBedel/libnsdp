
# An open implementation of the Netgear Switch Discovery Protocol

## libnsdp

libnsdp provides an API to manipulate NSDP packets and a socket abstraction.

## nsdp_client - A simple NSDP client based on libevent

nsdp_client allows scanning for NSDP capable devices, as well as reading
and writing properties on these devices. Currently the following
properties are supported:

* model
* hostname
* mac
* location
* ip
* netmask
* gateway
* password
* dhcp
* firmware-version, firmware-version-2, firmware-active
* reboot, factory-reset
* port-status
* port-statistics, reset-port-statistics
* cable-test, cable-test-result (raw hex)
* port-count
* vlan-engine
* vlan-port-members (`VID:PORTS`)
* vlan-members (`VID:PORTS:TAGGED_PORTS`)
* port-pvid (`PORT:PVID`)
* qos-mode (`port-based` or `802.1p`)
* port-priority (`PORT:PRIORITY`)
* port-ingress-limit, port-egress-limit, port-broadcast-limit (`PORT:RATE`)
* broadcast-filter
* port-mirror (raw hex)
* igmp-snooping (raw hex)
* block-unknown-multicast
* igmp-header-validation
* serial-number
* loop-detection

Properties that are not known yet are printed as raw hex, and can be
read by giving their tag number, for example `0x7400`.

### Writing properties

Writing properties requires the switch password, given with `-p` or in
the `NSDP_PASSWORD` environment variable:

    NSDP_PASSWORD=secret nsdp_client -i eth0 write 00:11:22:33:44:55 hostname sw1

Newer firmwares (for example the GS108PEv3 2.06.x) don't accept the plain
text password anymore. The client first reads a nonce from the switch
(property 0x0017) and sends a hash of the switch MAC, password and nonce
(property 0x0018). If the switch doesn't return a nonce, the plain text
password property is used instead.

## Dependencies

nsdp_client requires libevent to be installed

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#include "nsdp_property.h"

#define NSDP_PROPERTY_DESC(tg,n,d,tp)      \
  {                                        \
    .tag  = NSDP_PROPERTY_##tg,            \
    .name = n,                             \
    .desc = d,                             \
    .type = &nsdp_property_type_##tp       \
  }

static const struct nsdp_property_desc nsdp_property_desc[] = {
  NSDP_PROPERTY_DESC(MODEL, "model", "Hardware Model", str),
  NSDP_PROPERTY_DESC(HOSTNAME, "hostname", "Hostname", str),
  NSDP_PROPERTY_DESC(MAC, "mac", "Management Mac Adress", str),
  NSDP_PROPERTY_DESC(LOCATION, "location", "Location", str),
  NSDP_PROPERTY_DESC(IP, "ip", "Management IP Address", ip4),
  NSDP_PROPERTY_DESC(NETMASK, "netmask", "Management IP Netmask", ip4),
  NSDP_PROPERTY_DESC(GATEWAY, "gateway", "Management IP Gateway", ip4),
  NSDP_PROPERTY_DESC(PASSWORD, "password", "Management Password", str),
  NSDP_PROPERTY_DESC(DHCP, "dhcp", "Use DHCP", u8),
  NSDP_PROPERTY_DESC(FIRMWARE_VERSION, "firmware-version",
                     "Firmware Version", str),
  NSDP_PROPERTY_DESC(FIRMWARE_VERSION_2, "firmware-version-2",
                     "Second Firmware Version", str),
  NSDP_PROPERTY_DESC(FIRMWARE_ACTIVE, "firmware-active",
                     "Active Firmware", u8),
  NSDP_PROPERTY_DESC(REBOOT, "reboot", "Reboot", u8),
  NSDP_PROPERTY_DESC(AUTH_NONCE, "auth-nonce", "Authentication Nonce", hex),
  NSDP_PROPERTY_DESC(AUTH_HASH, "auth-hash", "Authentication Hash", hex),
  NSDP_PROPERTY_DESC(FACTORY_RESET, "factory-reset", "Factory Reset", u8),
  NSDP_PROPERTY_DESC(PORT_STATUS, "port-status", "Port Status", port_status),
  NSDP_PROPERTY_DESC(PORT_STATISTICS, "port-statistics",
                     "Port Statistics", port_statistics),
  NSDP_PROPERTY_DESC(RESET_PORT_STATISTICS, "reset-port-statistics",
                     "Reset Port Statistics", u8),
  NSDP_PROPERTY_DESC(CABLE_TEST, "cable-test", "Cable Test", hex),
  NSDP_PROPERTY_DESC(CABLE_TEST_RESULT, "cable-test-result",
                     "Cable Test Result", hex),
  NSDP_PROPERTY_DESC(PORT_COUNT, "port-count", "Port Count", u8),
  NSDP_PROPERTY_DESC(VLAN_ENGINE, "vlan-engine", "VLAN Engine", vlan_engine),
  NSDP_PROPERTY_DESC(VLAN_PORT_MEMBERS, "vlan-port-members",
                     "Port Based VLAN Members", vlan_members),
  NSDP_PROPERTY_DESC(VLAN_MEMBERS, "vlan-members", "VLAN Members",
                     vlan_members),
  NSDP_PROPERTY_DESC(PORT_PVID, "port-pvid", "Port PVID", port_pvid),
  NSDP_PROPERTY_DESC(QOS_MODE, "qos-mode", "QoS Mode", qos_mode),
  NSDP_PROPERTY_DESC(PORT_PRIORITY, "port-priority", "Port Priority",
                     port_u8),
  NSDP_PROPERTY_DESC(PORT_INGRESS_LIMIT, "port-ingress-limit",
                     "Port Ingress Rate Limit", port_u32),
  NSDP_PROPERTY_DESC(PORT_EGRESS_LIMIT, "port-egress-limit",
                     "Port Egress Rate Limit", port_u32),
  NSDP_PROPERTY_DESC(BROADCAST_FILTER, "broadcast-filter",
                     "Broadcast Filtering", u8),
  NSDP_PROPERTY_DESC(PORT_BROADCAST_LIMIT, "port-broadcast-limit",
                     "Port Broadcast Rate Limit", port_u32),
  NSDP_PROPERTY_DESC(PORT_MIRROR, "port-mirror", "Port Mirroring", hex),
  NSDP_PROPERTY_DESC(IGMP_SNOOPING, "igmp-snooping", "IGMP Snooping", hex),
  NSDP_PROPERTY_DESC(BLOCK_UNKNOWN_MULTICAST, "block-unknown-multicast",
                     "Block Unknown Multicast", u8),
  NSDP_PROPERTY_DESC(IGMP_HEADER_VALIDATION, "igmp-header-validation",
                     "IGMP Header Validation", u8),
  NSDP_PROPERTY_DESC(SERIAL_NUMBER, "serial-number", "Serial Number",
                     serial_number),
  NSDP_PROPERTY_DESC(LOOP_DETECTION, "loop-detection", "Loop Detection", u8),
};

const struct nsdp_property_desc*
  nsdp_get_property_desc_from_tag(nsdp_tag_t tag)
{
  int i;

  for (i = 0 ; i < ARRAY_SIZE(nsdp_property_desc) ; i += 1)
    if (nsdp_property_desc[i].tag == tag)
      return &nsdp_property_desc[i];

  return NULL;
}

const struct nsdp_property_desc*
  nsdp_get_property_desc_from_name(const char *name)
{
  int i;

  if (!name || !name[0])
      return NULL;

  for (i = 0 ; i < ARRAY_SIZE(nsdp_property_desc) ; i += 1)
    if (!strcmp(name, nsdp_property_desc[i].name))
      return &nsdp_property_desc[i];

  return NULL;
}

const struct nsdp_property_desc*
  nsdp_get_property_desc(const char *name)
{
  if (!name || !name[0])
      return NULL;

  return isdigit(name[0]) ?
    nsdp_get_property_desc_from_tag(strtol(name, NULL, 0)) :
    nsdp_get_property_desc_from_name(name);
}

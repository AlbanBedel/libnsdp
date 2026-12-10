#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "nsdp_types.h"
#include "nsdp_property_types.h"

#define NSDP_PROPERTY_TYPE(name)                                        \
  nsdp_property_type_t nsdp_property_type_##name =                      \
  {                                                                     \
    .to_text = nsdp_read_##name##_property,                             \
    .from_text = nsdp_write_##name##_property,                          \
  }

#define NSDP_RO_PROPERTY_TYPE(name)                                     \
  nsdp_property_type_t nsdp_property_type_##name =                      \
  {                                                                     \
    .to_text = nsdp_read_##name##_property,                             \
    .from_text = nsdp_no_write_property,                                \
  }

#define NSDP_WO_PROPERTY_TYPE(name)                                     \
  nsdp_property_type_t nsdp_property_type_##name =                      \
  {                                                                     \
    .to_text = nsdp_no_read_property,                                   \
    .from_text = nsdp_write_##name##_property,                          \
  }

struct nsdp_enumeration {
  const char* name;
  int value;
};

static int nsdp_no_write_property(const char* txt, void *data,
                                   unsigned data_size)
{
  return -EINVAL;
}

static int nsdp_no_read_property(const void *data, unsigned data_size,
                                 char* txt, unsigned txt_size)
{
  return -EINVAL;
}

static int nsdp_enum_from_text(const struct nsdp_enumeration *enu,
                               const char* txt, int* val)
{
  int i;
  char* end;

  for (i = 0 ; enu && enu[i].name ; i += 1) {
    if (!strcmp(enu[i].name, txt)) {
      if (val)
        *val = enu[i].value;
      return 0;
    }
  }
  i = strtol(txt, &end, 0);
  if (val)
    *val = i;
  return end > txt ? 0 : -EINVAL;
}

static int nsdp_enum_to_text(const struct nsdp_enumeration *enu,
                              int val, char* txt, unsigned txt_size)
{
  int i;
  for (i = 0 ; enu && enu[i].name ; i += 1) {
    if (enu[i].value == val)
      return snprintf(txt, txt_size, "%s", enu[i].name);
  }
  return snprintf(txt, txt_size, "%d", val);
}

static int nsdp_write_u8_enum_property(const struct nsdp_enumeration *enu,
                                       const char* txt, void *data,
                                       unsigned data_size)
{
  int val, err;

  if (data_size == 0)
    return 1;

  err = nsdp_enum_from_text(enu, txt, &val);
  if (err)
    return err;

  if (val < 0 || val > 0xFF)
    return -EINVAL;

  ((uint8_t*)data)[0] = val;
  return 1;
}

static int nsdp_read_u8_enum_property(const struct nsdp_enumeration *enu,
                                      const void *data,
                                      unsigned data_size,
                                      char* txt, unsigned txt_size)
{
  if (data_size != 1)
    return -E2BIG;

  nsdp_enum_to_text(enu, ((uint8_t*)data)[0], txt, txt_size);
  return 1;
}

#define NSDP_ENUM_PROPERTY_WRITER(name, data_type, enum_desc)   \
  static int nsdp_write_##name##_property(const char* txt,      \
                                          void *data,           \
                                          unsigned data_size)   \
  {                                                             \
    return nsdp_write_##data_type##_enum_property(enum_desc,    \
                                                  txt,          \
                                                  data,         \
                                                  data_size);   \
  }

#define NSDP_ENUM_PROPERTY_READER(name, data_type, enum_desc)   \
  static int nsdp_read_##name##_property(const void *data,      \
                                         unsigned data_size,    \
                                         char* txt,             \
                                         unsigned txt_size)     \
  {                                                             \
    return nsdp_read_##data_type##_enum_property(enum_desc,     \
                                               data, data_size, \
                                               txt, txt_size);  \
  }

#define NSDP_ENUM_PROPERTY_TYPE(name, data_type)                \
  NSDP_ENUM_PROPERTY_WRITER(name, data_type, name##_enum)       \
  NSDP_ENUM_PROPERTY_READER(name, data_type, name##_enum)       \
  NSDP_PROPERTY_TYPE(name)

static int nsdp_write_str_property(const char* txt, void *data,
                                   unsigned data_size)
{
  int len = strlen(txt);

  if (data_size == 0)
    return len;

  if (data_size < len)
    return -E2BIG;

  memcpy(data, txt, len);
  return len;
}

static int nsdp_read_str_property(const void *data, unsigned data_size,
                                  char* txt, unsigned txt_size)
{
  if (txt_size < data_size+1)
    return -E2BIG;

  memcpy(txt, data, data_size);
  txt[data_size] = 0;
  return data_size;
}
NSDP_PROPERTY_TYPE(str);

static int nsdp_write_hex_property(const char* txt, void *data,
                                   unsigned data_size)
{
  uint8_t *buf = data;
  unsigned len = 0;
  int hi = -1;

  for (; *txt ; txt += 1) {
    int v;
    if (*txt >= '0' && *txt <= '9')
      v = *txt - '0';
    else if (*txt >= 'a' && *txt <= 'f')
      v = *txt - 'a' + 10;
    else if (*txt >= 'A' && *txt <= 'F')
      v = *txt - 'A' + 10;
    else if (*txt == ':' || *txt == ' ' || *txt == '-')
      continue;
    else
      return -EINVAL;

    if (hi < 0) {
      hi = v;
      continue;
    }
    if (data_size > 0) {
      if (len >= data_size)
        return -E2BIG;
      buf[len] = (hi << 4) | v;
    }
    len += 1;
    hi = -1;
  }

  return hi < 0 ? len : -EINVAL;
}

static int nsdp_read_hex_property(const void *data, unsigned data_size,
                                  char* txt, unsigned txt_size)
{
  const uint8_t *buf = data;
  unsigned i;

  if (txt_size < data_size * 2 + 1)
    return -E2BIG;

  for (i = 0 ; i < data_size ; i += 1)
    sprintf(txt + i * 2, "%02" PRIx8, buf[i]);
  txt[data_size * 2] = 0;
  return data_size;
}
NSDP_PROPERTY_TYPE(hex);

static int nsdp_write_u8_property(const char* txt, void *data,
                                  unsigned data_size)
{
  return nsdp_write_u8_enum_property(NULL, txt, data, data_size);
}

static int nsdp_read_u8_property(const void *data, unsigned data_size,
                                 char* txt, unsigned txt_size)
{
  return nsdp_read_u8_enum_property(NULL, data, data_size, txt, txt_size);
}
NSDP_PROPERTY_TYPE(u8);

static int nsdp_write_ip4_property(const char* txt, void *data,
                                   unsigned data_size)
{
  struct in_addr *addr = data;

  if (data_size == 0)
    return sizeof(*addr);

  if (data_size < sizeof(*addr))
    return -E2BIG;

  if (!inet_aton(txt, addr))
    return -EINVAL;

  return sizeof(*addr);
}

static int nsdp_read_ip4_property(const void *data, unsigned data_size,
                                  char* txt, unsigned txt_size)
{
  const struct in_addr *addr = data;
  char *ip4;

  if (data_size != sizeof(*addr))
    return -EINVAL;

  ip4 = inet_ntoa(*addr);
  if (!ip4)
    return -EINVAL;

  snprintf(txt, txt_size, "%s", ip4);
  return sizeof(addr);
}
NSDP_PROPERTY_TYPE(ip4);

static int nsdp_write_mac_property(const char* txt, void *data,
                                   unsigned data_size)
{
  uint8_t *addr = data;

  if (data_size == 0)
    return sizeof(nsdp_mac_t);

  if (data_size < sizeof(nsdp_mac_t))
    return -E2BIG;

  sscanf(txt,
         "%" SCNx8 ":%" SCNx8 ":%" SCNx8
         ":%" SCNx8 ":%" SCNx8 ":%" SCNx8,
         &addr[0], &addr[1], &addr[2],
         &addr[3], &addr[4], &addr[5]);

  return sizeof(nsdp_mac_t);
}

static int nsdp_read_mac_property(const void *data, unsigned data_size,
                                  char* txt, unsigned txt_size)
{
  const uint8_t *addr = data;

  if (data_size != sizeof(nsdp_mac_t))
    return -EINVAL;

  snprintf(txt, txt_size,
           "%02" PRIx8 ":%02" PRIx8 ":%02" PRIx8
           ":%02" PRIx8 ":%02" PRIx8 ":%02" PRIx8,
           addr[0], addr[1], addr[2],
           addr[3], addr[4], addr[5]);
  return sizeof(nsdp_mac_t);
}
NSDP_PROPERTY_TYPE(mac);

static int nsdp_write_port_status_property(const char* txt, void *data,
                                           unsigned data_size)
{
  unsigned port_id;
  char state[32];
  uint8_t* status = data;

  if (data_size == 0)
    return 3;

  if (data_size < 3)
    return -E2BIG;

  if (sscanf(txt, "%u:%31s", &port_id, state) != 2)
    return -EINVAL;

  // Port ID
  if (port_id > 0xFF)
    return -ERANGE;
  status[0] = port_id;

  // Port state
  if (!strcmp(state, "Disconnected") ||
      !strcmp(state, "disconnected") ||
      !strcmp(state, "Down") ||
      !strcmp(state, "down"))
    status[1] = 0;
  else if (!strcmp(state, "10M"))
    status[1] = 1;
  else if (!strcmp(state, "100M"))
    status[1] = 3;
  else if (!strcmp(state, "1000M") ||
           !strcmp(state, "1G"))
    status[1] = 5;
  else
    return -EINVAL;

  // Admin status?
  status[3] = 1;
  return 3;
}

static int nsdp_read_port_status_property(const void *data, unsigned data_size,
                                          char* txt, unsigned txt_size)
{
  const uint8_t* status = data;
  const char* state;

  if (data_size != 3)
    return -EINVAL;

  if (status[1] == 0)
    state = "Disconnected";
  else if (status[1] <= 2)
    state = "10M";
  else if (status[1] <= 4)
    state = "100M";
  else if (status[1] == 5)
    state = "1000M";
  else
    state = "Unknown";

  snprintf(txt, txt_size, "%d:%s", status[0], state);
  return 3;
}
NSDP_PROPERTY_TYPE(port_status);

static int nsdp_read_port_statistics_property(const void *data,
                                              unsigned data_size,
                                              char* txt, unsigned txt_size)
{
  const uint8_t *stat = data;

  if (data_size < (1 + 6*8))
    return -EINVAL;

  snprintf(txt, txt_size, "%d:rx=%" PRId64 ",tx=%" PRId64,
           stat[0], nsdp_get_u64be(stat+1), nsdp_get_u64be(stat+1+8));
  return 1 + 6*8;
}
NSDP_RO_PROPERTY_TYPE(port_statistics);

static const struct nsdp_enumeration vlan_engine_enum[] = {
  {
    .value = 1,
    .name  = "VLAN Port Based",
  },{
    .value = 2,
    .name  = "VLAN ID Based",
  },{
    .value = 3,
    .name  = "802.1Q Port Based",
  },{
    .value = 4,
    .name  = "802.1Q Extended",
  },{
  }
};
NSDP_ENUM_PROPERTY_TYPE(vlan_engine, u8);

static int nsdp_read_port_pvid_property(const void *data,
                                        unsigned data_size,
                                        char* txt, unsigned txt_size)
{
  const uint8_t *stat = data;

  if (data_size < 3)
    return -EINVAL;

  snprintf(txt, txt_size, "%d:%" PRId16,
           stat[0], nsdp_get_u16be(stat+1));
  return 3;
}
NSDP_RO_PROPERTY_TYPE(port_pvid);

static int nsdp_read_vlan_members_property(const void *data,
                                           unsigned data_size,
                                           char* txt, unsigned txt_size)
{
  const uint8_t *stat = data;
  char desc[9], tagged[9];
  int i, desc_pos = 0;

  if (data_size < 3)
    return -EINVAL;

  for (i = 0 ; i < 8 ; i += 1) {
    if (stat[2] & (0x80 >> i))
      desc[desc_pos++] = (char)i+'1';
  }
  desc[desc_pos++] = 0;

  if (data_size < 4) {
    snprintf(txt, txt_size, "%" PRIu16 ":%s", nsdp_get_u16be(stat), desc);
    return 3;
  }

  // 802.1Q: the last byte gives the tagged ports
  desc_pos = 0;
  for (i = 0 ; i < 8 ; i += 1) {
    if (stat[3] & (0x80 >> i))
      tagged[desc_pos++] = (char)i+'1';
  }
  tagged[desc_pos++] = 0;

  snprintf(txt, txt_size, "%" PRIu16 ":%s:%s",
           nsdp_get_u16be(stat), desc, tagged);
  return 4;
}
NSDP_RO_PROPERTY_TYPE(vlan_members);

/* Port number followed by a u8 value */
static int nsdp_write_port_u8_property(const char* txt, void *data,
                                       unsigned data_size)
{
  unsigned port, val;
  uint8_t *buf = data;

  if (data_size == 0)
    return 2;
  if (data_size < 2)
    return -E2BIG;
  if (sscanf(txt, "%u:%u", &port, &val) != 2)
    return -EINVAL;
  if (port > 0xFF || val > 0xFF)
    return -ERANGE;

  buf[0] = port;
  buf[1] = val;
  return 2;
}

static int nsdp_read_port_u8_property(const void *data, unsigned data_size,
                                      char* txt, unsigned txt_size)
{
  const uint8_t *buf = data;

  if (data_size != 2)
    return -EINVAL;

  snprintf(txt, txt_size, "%u:%u", buf[0], buf[1]);
  return 2;
}
NSDP_PROPERTY_TYPE(port_u8);

/* Port number followed by a big endian u32 value */
static int nsdp_write_port_u32_property(const char* txt, void *data,
                                        unsigned data_size)
{
  unsigned port;
  unsigned long val;
  uint8_t *buf = data;

  if (data_size == 0)
    return 5;
  if (data_size < 5)
    return -E2BIG;
  if (sscanf(txt, "%u:%lu", &port, &val) != 2)
    return -EINVAL;
  if (port > 0xFF || val > 0xFFFFFFFFUL)
    return -ERANGE;

  buf[0] = port;
  nsdp_set_u16be(buf + 1, val >> 16);
  nsdp_set_u16be(buf + 3, val & 0xFFFF);
  return 5;
}

static int nsdp_read_port_u32_property(const void *data, unsigned data_size,
                                       char* txt, unsigned txt_size)
{
  const uint8_t *buf = data;

  if (data_size != 5)
    return -EINVAL;

  snprintf(txt, txt_size, "%u:%" PRIu32, buf[0], nsdp_get_u32be(buf + 1));
  return 5;
}
NSDP_PROPERTY_TYPE(port_u32);

static const struct nsdp_enumeration qos_mode_enum[] = {
  {
    .value = 1,
    .name  = "port-based",
  },{
    .value = 2,
    .name  = "802.1p",
  },{
  }
};
NSDP_ENUM_PROPERTY_TYPE(qos_mode, u8);

/* Serial number: a flag byte followed by a NUL terminated string */
static int nsdp_read_serial_number_property(const void *data,
                                            unsigned data_size,
                                            char* txt, unsigned txt_size)
{
  const char *str = (const char *)data + 1;

  if (data_size < 2)
    return -EINVAL;

  snprintf(txt, txt_size, "%.*s", (int)strnlen(str, data_size - 1), str);
  return data_size;
}
NSDP_RO_PROPERTY_TYPE(serial_number);

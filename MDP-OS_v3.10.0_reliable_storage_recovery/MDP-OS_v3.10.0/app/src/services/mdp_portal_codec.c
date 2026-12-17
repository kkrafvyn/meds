#include "mdp/mdp_portal_codec.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>

static bool eq(const char *a, size_t n, const char *b) {
  if (n != strlen(b))
    return false;
  for (size_t i = 0; i < n; i++) {
    char c = a[i];
    if (c >= 'A' && c <= 'Z')
      c = (char)(c + 32);
    if (c != b[i])
      return false;
  }
  return true;
}
static const char *endline(const char *p, const char *end) {
  for (; p + 1 < end; p++)
    if (p[0] == '\r' && p[1] == '\n')
      return p;
  return NULL;
}
static int headers(const char *data, size_t used, struct mdp_portal_request *r,
                   size_t *total) {
  const char *end = data + used, *p = data, *line = endline(p, end);
  bool length_seen = false, auth_seen = false;
  size_t bodylen = 0;
  if (!line)
    return -EAGAIN;
  const char *space = memchr(p, ' ', (size_t)(line - p));
  if (!space || space == p || (size_t)(space - p) >= sizeof(r->method))
    return -EINVAL;
  memcpy(r->method, p, (size_t)(space - p));
  r->method[space - p] = '\0';
  p = space + 1;
  space = memchr(p, ' ', (size_t)(line - p));
  if (!space || p == space || *p != '/' ||
      (size_t)(space - p) >= sizeof(r->path))
    return -EINVAL;
  memcpy(r->path, p, (size_t)(space - p));
  r->path[space - p] = '\0';
  if ((size_t)(line - space) != 9U || memcmp(space + 1, "HTTP/1.1", 8) != 0)
    return -EINVAL;
  if (strcmp(r->method, "GET") && strcmp(r->method, "POST"))
    return -ENOTSUP;
  p = line + 2;
  while (true) {
    line = endline(p, end);
    if (!line)
      return -EAGAIN;
    if (line == p) {
      r->body = line + 2;
      r->body_length = bodylen;
      break;
    }
    const char *colon = memchr(p, ':', (size_t)(line - p));
    if (!colon || colon == p || *p == ' ' || *p == '\t')
      return -EINVAL;
    const char *v = colon + 1;
    while (v < line && (*v == ' ' || *v == '\t'))
      v++;
    const char *ve = line;
    while (ve > v && (ve[-1] == ' ' || ve[-1] == '\t'))
      ve--;
    if (eq(p, (size_t)(colon - p), "transfer-encoding"))
      return -ENOTSUP;
    if (eq(p, (size_t)(colon - p), "content-length")) {
      if (length_seen || v == ve)
        return -EINVAL;
      length_seen = true;
      for (; v < ve; v++) {
        if (*v < '0' || *v > '9' || bodylen > 2048U)
          return -EINVAL;
        bodylen = bodylen * 10U + (size_t)(*v - '0');
      }
      if (bodylen > 2048U)
        return -EMSGSIZE;
    }
    if (eq(p, (size_t)(colon - p), "authorization")) {
      if (auth_seen || ve - v != 71 || memcmp(v, "Bearer ", 7) != 0)
        return -EACCES;
      memcpy(r->bearer, v + 7, 64);
      r->bearer[64] = '\0';
      auth_seen = true;
    }
    p = line + 2;
  }
  if (strcmp(r->method, "POST") == 0 && !length_seen)
    return -EINVAL;
  if (strcmp(r->method, "GET") == 0 && bodylen)
    return -EINVAL;
  *total = (size_t)(r->body - data) + bodylen;
  return 0;
}
int mdp_portal_frame_size(const char *data, size_t used, size_t capacity,
                          size_t *expected) {
  if (!data || !expected || used >= capacity)
    return -EMSGSIZE;
  if (memchr(data, '\0', used))
    return -EINVAL;
  struct mdp_portal_request r = {0};
  int rc = headers(data, used, &r, expected);
  if (rc)
    return rc;
  if (*expected >= capacity)
    return -EMSGSIZE;
  if (used > *expected)
    return -EINVAL;
  return 0;
}
int mdp_portal_request_decode(const char *data, size_t used,
                              struct mdp_portal_request *r) {
  if (!data || !r)
    return -EINVAL;
  memset(r, 0, sizeof(*r));
  size_t total = 0;
  int rc = headers(data, used, r, &total);
  if (rc)
    return rc;
  return used == total ? 0 : -EAGAIN;
}
static void ws(const char **p, const char *end) {
  while (*p < end && (**p == ' ' || **p == '\t' || **p == '\r' || **p == '\n'))
    (*p)++;
}
static int hex(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}
static int u16(const char **p, const char *end, uint32_t *value) {
  if (end - *p < 4)
    return -EINVAL;
  *value = 0;
  for (int i = 0; i < 4; i++) {
    int h = hex(*(*p)++);
    if (h < 0)
      return -EINVAL;
    *value = (*value << 4) | (uint32_t)h;
  }
  return 0;
}
static int string(const char **p, const char *end, char *out, size_t cap) {
  if (*p == end || *(*p)++ != '"')
    return -EINVAL;
  size_t n = 0;
  while (*p < end) {
    uint32_t c = (unsigned char)*(*p)++;
    if (c == '"') {
      out[n] = '\0';
      return 0;
    }
    if (c < 32)
      return -EINVAL;
    if (c == '\\') {
      if (*p == end)
        return -EINVAL;
      c = (unsigned char)*(*p)++;
      switch (c) {
      case '"':
      case '\\':
      case '/':
        break;
      case 'b':
        c = 8;
        break;
      case 'f':
        c = 12;
        break;
      case 'n':
        c = 10;
        break;
      case 'r':
        c = 13;
        break;
      case 't':
        c = 9;
        break;
      case 'u': {
        if (u16(p, end, &c))
          return -EINVAL;
        if (c >= 0xd800 && c <= 0xdbff) {
          uint32_t lo;
          if (end - *p < 6 || (*p)[0] != '\\' || (*p)[1] != 'u')
            return -EINVAL;
          *p += 2;
          if (u16(p, end, &lo) || lo < 0xdc00 || lo > 0xdfff)
            return -EINVAL;
          c = 0x10000 + ((c - 0xd800) << 10) + (lo - 0xdc00);
        } else if (c >= 0xdc00 && c <= 0xdfff)
          return -EINVAL;
        if (c == 0)
          return -EINVAL;
        unsigned bytes = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
        if (n + bytes >= cap)
          return -EMSGSIZE;
        if (bytes == 1)
          out[n++] = (char)c;
        else {
          unsigned shift = 6 * (bytes - 1);
          out[n++] = (char)((bytes == 2   ? 0xc0
                             : bytes == 3 ? 0xe0
                                          : 0xf0) |
                            (c >> shift));
          while (shift) {
            shift -= 6;
            out[n++] = (char)(0x80 | ((c >> shift) & 0x3f));
          }
        }
        continue;
      }
      default:
        return -EINVAL;
      }
    }
    if (n + 1 >= cap)
      return -EMSGSIZE;
    out[n++] = (char)c;
  }
  return -EINVAL;
}
int mdp_portal_wifi_decode(const char *json, size_t length,
                           struct mdp_portal_wifi_form *form) {
  if (!json || !form || !length)
    return -EINVAL;
  memset(form, 0, sizeof(*form));
  const char *p = json, *end = json + length;
  unsigned seen = 0;
  ws(&p, end);
  if (p == end || *p++ != '{')
    return -EINVAL;
  ws(&p, end);
  while (p < end && *p != '}') {
    char key[24];
    int rc = string(&p, end, key, sizeof(key));
    if (rc)
      return rc;
    ws(&p, end);
    if (p == end || *p++ != ':')
      return -EINVAL;
    ws(&p, end);
    unsigned bit = strcmp(key, "ssid") == 0           ? 1U
                   : strcmp(key, "password") == 0     ? 2U
                   : strcmp(key, "open_network") == 0 ? 4U
                                                      : 0U;
    if (!bit || (seen & bit))
      return -EINVAL;
    seen |= bit;
    if (bit == 4) {
      if (end - p >= 4 && !memcmp(p, "true", 4)) {
        form->open_network = true;
        p += 4;
      } else if (end - p >= 5 && !memcmp(p, "false", 5)) {
        p += 5;
      } else
        return -EINVAL;
    } else {
      rc = string(&p, end, bit == 1 ? form->ssid : form->password,
                  bit == 1 ? sizeof(form->ssid) : sizeof(form->password));
      if (rc)
        return rc;
    }
    ws(&p, end);
    if (p < end && *p == ',') {
      p++;
      ws(&p, end);
      if (p == end || *p == '}')
        return -EINVAL;
    } else
      break;
  }
  if (p == end || *p++ != '}')
    return -EINVAL;
  ws(&p, end);
  return p == end && (seen & 1U) && form->ssid[0] ? 0 : -EINVAL;
}
void mdp_json_put(struct mdp_json_writer *w, const char *s) {
  if (w->error)
    return;
  size_t n = strlen(s);
  if (w->used + n >= w->capacity) {
    w->error = -ENOSPC;
    return;
  }
  memcpy(w->data + w->used, s, n + 1);
  w->used += n;
}
void mdp_json_string(struct mdp_json_writer *w, const char *s) {
  static const char h[] = "0123456789abcdef";
  mdp_json_put(w, "\"");
  for (; s && *s; s++) {
    unsigned char c = (unsigned char)*s;
    char b[7] = {0};
    if (c == '"' || c == '\\') {
      b[0] = '\\';
      b[1] = (char)c;
    } else if (c < 32) {
      b[0] = '\\';
      b[1] = 'u';
      b[2] = '0';
      b[3] = '0';
      b[4] = h[c >> 4];
      b[5] = h[c & 15];
    } else
      b[0] = (char)c;
    mdp_json_put(w, b);
  }
  mdp_json_put(w, "\"");
}

int mdp_portal_product_decode(const char *json, size_t length, char id[32]) {
  if (!json || !id)
    return -EINVAL;
  const char *p = json, *end = json + length;
  char key[24];
  ws(&p, end);
  if (p == end || *p++ != '{')
    return -EINVAL;
  ws(&p, end);
  if (string(&p, end, key, sizeof(key)) || strcmp(key, "product_id"))
    return -EINVAL;
  ws(&p, end);
  if (p == end || *p++ != ':')
    return -EINVAL;
  ws(&p, end);
  if (string(&p, end, id, 32))
    return -EINVAL;
  ws(&p, end);
  if (p == end || *p++ != '}')
    return -EINVAL;
  ws(&p, end);
  return p == end && id[0] ? 0 : -EINVAL;
}

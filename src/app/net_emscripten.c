#ifdef __EMSCRIPTEN__

#include "net.h"

#include <emscripten.h>

void net_init()
{
  EM_ASM({ net.init(); });
}

void net_quit()
{
  EM_ASM({ net.quit(); });
}

void net_disconnect()
{
  EM_ASM({ net.disconnect(); });
}

void net_server(const char* address, unsigned int port)
{
  EM_ASM({ net.server($0, $1); }, address, port);
}

void net_client(const char* address, unsigned int port)
{
  EM_ASM({ net.client($0, $1); }, address, port);
}

unsigned int net_update()
{
  return EM_ASM_INT({ return net.update(); });
}

unsigned int net_send_stream(const void* data, unsigned int size)
{
  return EM_ASM_INT({ return net.send_stream($0, $1); }, data, size);
}

unsigned int net_recv_stream(void* data, unsigned int size)
{
  return EM_ASM_INT({ return net.recv_stream($0, $1); }, data, size);
}

unsigned int net_send_datagram(const void* data, unsigned int size)
{
  return EM_ASM_INT({ return net.send_datagram($0, $1); }, data, size);
}

unsigned int net_recv_datagram(void* data, unsigned int size)
{
  return EM_ASM_INT({ return net.recv_datagram($0, $1); }, data, size);
}

#endif

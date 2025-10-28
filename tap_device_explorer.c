#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <net/if.h>
#include <linux/if_tun.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/epoll.h>

#define TUNTAP_DEV "/dev/net/tun"
#define BUF_LEN (4 * 1024)

#define TAP0_IF_NAME "tap0"
#define TAP1_IF_NAME "tap1"

const char HEX[] = {
  '0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f',
};

void hex(char *src, char *dst, ssize_t count) {
  for (ssize_t i = 0; i < count; i++) {
    unsigned char data = src[i];
    dst[2 * i] = HEX[data >> 4];
    dst[2 * i + 1] = HEX[data & 0xf];
  }
  dst[2 * count] = '\0';
}


int get_tap_fd(const char *name) {
  int tap_fd = open(TUNTAP_DEV, O_RDWR);
  if (tap_fd == -1) {
    return 1;
  }

  struct ifreq ifr;
  memset(&ifr, 0, sizeof(ifr));
  ifr.ifr_flags = IFF_TAP | IFF_NO_PI;
  strncpy(ifr.ifr_name, name, IFNAMSIZ);

  int ret = ioctl(tap_fd, TUNSETIFF, &ifr);
  if (ret == -1) {
    close(tap_fd);
    perror("ioctl fails:");
    return 1;
  }
  return tap_fd;
}

unsigned char *make_eth_frame(const unsigned char *src,
                              const unsigned char *dst, unsigned char *payload,
                              size_t payload_len, size_t *len) {
  unsigned char* frame = NULL;
  if (payload_len == 0) {
    return frame;
  } else if (payload_len < 46) {
    frame = malloc(64);
    memset(frame, 0, 64);
    memcpy(frame, dst, 6);
    memcpy(frame + 6, src, 6);
    memcpy(frame + 12, payload, payload_len);
    *len = 64;
    return frame;
  } else if (payload_len <= 1500) {
    frame = malloc(18 + payload_len);
    memset(frame, 0, 18 + payload_len);
    memcpy(frame, dst, 6);
    memcpy(frame + 6, src, 6);
    memcpy(frame + 12, payload, payload_len);
    *len = 18 + payload_len;
    return frame;
  } else {
    return frame;
  }
}


void print_mac(const unsigned char *mac)
{
  printf("%02x:%02x:%02x:%02x:%02x:%02x\n",
	 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

int main(void)
{
  int tap0_fd = get_tap_fd("tap0");
  int tap1_fd = get_tap_fd("tap1");
  //int tap1_fd = get_tap_fd("tap1");
  struct ifreq ifr;
  memset(&ifr, 0, sizeof(ifr));
  //strncpy(ifr.ifr_name, "tap0", IFNAMSIZ);
  int ret = ioctl(tap0_fd, SIOCGIFHWADDR, &ifr);
  if (ret)
    return -1;
  print_mac((unsigned char *)ifr.ifr_hwaddr.sa_data);

  unsigned char new_mac[6] = {0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
  memcpy(ifr.ifr_hwaddr.sa_data, new_mac, 6);
  ret = ioctl(tap0_fd, SIOCSIFHWADDR, &ifr);
  if (ret)
    return -1;
  unsigned char boardcast_mac[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
  unsigned char payload[3] = {0x11, 0x22, 0x33};
  size_t len = 0;
  unsigned char *frame = make_eth_frame(new_mac, boardcast_mac, payload, 3, &len);
  ssize_t n_write = write(tap0_fd, frame, len);
  if (n_write < 0) {
    perror("write");
    free(frame);
    close(tap0_fd);
    return -1;
  }

  unsigned char buf[1024];
  memset(buf, 0, 1024);
  ssize_t n_read = read(tap1_fd, buf, 1024);
  for (ssize_t i = 0; i < n_read; i++) {
    printf("%02x", buf[i]);
  }
  printf("\n");

  free(frame);
  close(tap1_fd);
  close(tap0_fd);
  return 0;
}


#if 0
#define MAX_EVENTS 10

int main(int argc, char **argv) {
  int tap0_fd = get_tap_fd("tap0");
  int tap1_fd = get_tap_fd("tap1");

  char buf[BUF_LEN];
  char output[2 * BUF_LEN + 1];
  memset(buf, 0, BUF_LEN);
  memset(output, 0, 2 * BUF_LEN + 1);

  char buf1[BUF_LEN];
  char output1[2 * BUF_LEN + 1];
  memset(buf1, 0, BUF_LEN);
  memset(output1, 0, 2 * BUF_LEN + 1);
  int epollfd, active_fds;
  struct epoll_event ev, events[MAX_EVENTS];
  epollfd = epoll_create1(0);
  if (epollfd == -1) {
    perror("epoll_create1");
    close(tap0_fd);
    close(tap1_fd);
    return 1;
  }

  ev.events = EPOLLIN;
  ev.data.fd = tap0_fd;
  if (epoll_ctl(epollfd, EPOLL_CTL_ADD, tap0_fd, &ev) == -1) {
    perror("epoll_ctl: tap0");
    close(epollfd);
    close(tap0_fd);
    close(tap1_fd);
  }

  ev.events = EPOLLIN;
  ev.data.fd = tap1_fd;
  if (epoll_ctl(epollfd, EPOLL_CTL_ADD, tap1_fd, &ev) == -1) {
    perror("epoll_ctl: tap1");
    close(epollfd);
    close(tap0_fd);
    close(tap1_fd);
  }

  while (1) {
    active_fds = epoll_wait(epollfd, events, MAX_EVENTS, -1);
    if (active_fds == -1) {
      perror("epoll_wait");
      close(epollfd);
      close(tap0_fd);
      close(tap1_fd);
    }

    for (int i = 0; i < active_fds; i++) {
      if (events[i].data.fd == tap0_fd) {
        ssize_t count = read(tap0_fd, buf, BUF_LEN);
	if (count < 0) {
	  close(epollfd);
	  close(tap0_fd);
	  close(tap1_fd);
	  return 1;
	}
	hex(buf, output, count);
        fprintf(stderr, "%s\n", output);
      } else if (events[i].data.fd == tap1_fd) {
        ssize_t count = read(tap1_fd, buf1, BUF_LEN);
	if (count < 0) {
	  close(epollfd);
	  close(tap0_fd);
	  close(tap1_fd);
	  return 1;
	}
	hex(buf1, output1, count);
        fprintf(stderr, "%s\n", output1);
      }
    }
  }
  close(epollfd);
  close(tap0_fd);
  close(tap1_fd);
  
  return 0;
}
#endif

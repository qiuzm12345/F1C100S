/*
**************************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									           mod_tcpip win module
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : vine_socket.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2014-07-09
**************************************************************************************************************
*/
#ifndef __VINE_SOCKET_H__
#define __VINE_SOCKET_H__


#define VINE_SOCKET int

struct vine_sockaddr {
  __u8 sa_len;
  __u8 sa_family;
  char sa_data[14];
};

#define VINE_FD_SETSIZE    40
#define VINE_FD_SET(n, p)  ((p)->fd_bits[(n)/8] |=  (1 << ((n) & 7)))
#define VINE_FD_CLR(n, p)  ((p)->fd_bits[(n)/8] &= ~(1 << ((n) & 7)))
#define VINE_FD_ISSET(n,p) ((p)->fd_bits[(n)/8] &   (1 << ((n) & 7)))
#define VINE_FD_ZERO(p)    eLIBs_memset((void*)(p),0,sizeof(*(p)))
  
typedef struct vine_fd_set {
        unsigned char fd_bits [(VINE_FD_SETSIZE+7)/8];
      } vine_fd_set;


typedef __u32 vine_socklen_t;

struct vine_timeval {
  long    tv_sec;         /* seconds */
  long    tv_usec;        /* and microseconds */
};

struct vine_ip_addr {
  __u32 addr;
};
typedef struct vine_ip_addr vine_ip_addr_t;

struct vine_in_addr {
  __u32 s_addr;
};

struct vine_sockaddr_in {
  __u8 sin_len;
  __u8 sin_family;
  __u16 sin_port;
  struct vine_in_addr sin_addr;
  char sin_zero[8];
};

struct vine_hostent {
    char  *h_name;
    char **h_aliases;
    int    h_length;
    char **h_addr_list;
#define vine_h_addr h_addr_list[0]
};

/* Socket protocol types (TCP/UDP/RAW) */
#define VINE_SOCK_STREAM     1
#define VINE_SOCK_DGRAM      2
#define VINE_SOCK_RAW        3

#define VINE_AF_UNSPEC       0
#define VINE_AF_INET         2
#define VINE_PF_INET         VINE_AF_INET
#define VINE_PF_UNSPEC       VINE_AF_UNSPEC

/* These macros should be calculated by the preprocessor and are used
   with compile-time constants only (so that there is no little-endian
   overhead at runtime). */
#define VINE_PP_HTONS(x) ((((x) & 0xff) << 8) | (((x) & 0xff00) >> 8))
#define VINE_PP_NTOHS(x) VINE_PP_HTONS(x)
#define VINE_PP_HTONL(x) ((((x) & 0xff) << 24) | \
                     	 (((x) & 0xff00) << 8) | \
                     	 (((x) & 0xff0000UL) >> 8) | \
                     	 (((x) & 0xff000000UL) >> 24))
#define VINE_PP_NTOHL(x) VINE_PP_HTONL(x)

typedef void (*vine_dns_found_callback)(const char *name, vine_ip_addr_t *ipaddr, void *callback_arg);


#define VINE_SOL_SOCKET   0xfff    /* options for socket level */
#define VINE_SO_RCVTIMEO  0x1006    /* receive timeout */

#define VINE_SHUT_RD   0
#define VINE_SHUT_WR   1
#define VINE_SHUT_RDWR 2

typedef __u8  vine_err_t;
#define VINE_ERR_OK          0    /* No error, everything OK. */
#define VINE_ERR_MEM        -1    /* Out of memory error.     */
#define VINE_ERR_BUF        -2    /* Buffer error.            */
#define VINE_ERR_TIMEOUT    -3    /* Timeout.                 */
#define VINE_ERR_RTE        -4    /* Routing problem.         */
#define VINE_ERR_INPROGRESS -5    /* Operation in progress    */
#define VINE_ERR_VAL        -6    /* Illegal value.           */
#define VINE_ERR_WOULDBLOCK -7    /* Operation would block.   */
#define VINE_ERR_USE        -8    /* Address in use.          */
#define VINE_ERR_ISCONN     -9    /* Already connected.       */

#define VINE_ERR_IS_FATAL(e) ((e) < VINE_ERR_ISCONN)

#define VINE_ERR_ABRT       -10   /* Connection aborted.      */
#define VINE_ERR_RST        -11   /* Connection reset.        */
#define VINE_ERR_CLSD       -12   /* Connection closed.       */
#define VINE_ERR_CONN       -13   /* Not connected.           */

#define VINE_ERR_ARG        -14   /* Illegal argument.        */

#define VINE_ERR_IF         -15   /* Low-level netif error    */



/* commands for fnctl */
#define VINE_F_GETFL 3
#define VINE_F_SETFL 4

/* File status flags and file access modes for fnctl,
   these are bits in an int. */
#define VINE_O_NONBLOCK  1 /* nonblocking I/O */
#define VINE_O_NDELAY    1 /* same as O_NONBLOCK, for compatibility */



#define VINE_IPPROTO_IP      0
#define VINE_IPPROTO_TCP     6
#define VINE_IPPROTO_UDP     17
#define VINE_IPPROTO_UDPLITE 136

/*
 * Options for level IPPROTO_TCP
 */
#define VINE_TCP_NODELAY    0x01    /* don't delay send to coalesce packets */
#define VINE_TCP_KEEPALIVE  0x02    /* send KEEPALIVE probes when idle for pcb->keep_idle milliseconds */
#define VINE_TCP_KEEPIDLE   0x03    /* set pcb->keep_idle  - Same as TCP_KEEPALIVE, but use seconds for get/setsockopt */
#define VINE_TCP_KEEPINTVL  0x04    /* set pcb->keep_intvl - Use seconds for get/setsockopt */
#define VINE_TCP_KEEPCNT    0x05    /* set pcb->keep_cnt   - Use number of probes sent for get/setsockopt */



#endif /* __VINE_SOCKET_H__ */



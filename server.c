
#include <arpa/inet.h>  //Networking functions like inet_pton(), htons()
#include <netinet/in.h> //Defines Internet address structures.
#include <stdio.h>      //Standard I/O functions like printf()
#include <stdlib.h>     //Standard functions like exit()
#include <string.h>     //String operations like memset() and strlen()
#include <sys/socket.h> //Defines core socket functions and constants.
#include <time.h>
#include <unistd.h> //POSIX OS functions like close()

#define MAX_PACKET_SIZE 1024
#define PORT 8080

struct Packet {
  int sequence_number;
  double time_stamp;
};

double get_curr_time() {
  struct timespec time_stamp;
  clock_gettime(CLOCK_REALTIME, &time_stamp);
  return time_stamp.tv_sec + (time_stamp.tv_nsec / 1e9);
};

int main() {

  int server_fd, new_socket;

  double total_owd = 0.0;

  struct sockaddr_in address, client_addr;

  // stores the length of address structure
  socklen_t addrlen = sizeof(client_addr);
  struct Packet packet;

  // udp socket
  server_fd = socket(AF_INET, SOCK_DGRAM, 0);

  if (server_fd < 0) {
    perror("Socket creation failed");
    exit(EXIT_FAILURE);
  }

  address.sin_family = AF_INET; // IPv4 address family
  address.sin_addr.s_addr =
      INADDR_ANY;                 // Binds to all available network interfaces
  address.sin_port = htons(PORT); // Convert port number to network byte order

  if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
    perror("Bind failed");
    exit(EXIT_FAILURE);
  }

  printf("UDP Server listening on port %d\n", PORT);

  while (1) {
    int received_bytes = recvfrom(server_fd, &packet, sizeof(packet), 0,
                                  (struct sockaddr *)&client_addr, &addrlen);

    if (received_bytes > 0) {
      double received_time = get_curr_time();
      printf(
          "Received packets: Seq = %d, Sent Time = %.6f, Received Time: %.6f\n",
          packet.sequence_number, packet.time_stamp, received_time);

      sendto(server_fd, &packet, sizeof(packet), 0,
             (struct sockaddr *)&client_addr, addrlen);
    } else {
      perror("recvfrom failed");
    }
  }

  close(server_fd);
  return 0;
}

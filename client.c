
#include <arpa/inet.h>
#include <netinet/in.h> //Defines Internet address structures.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h> //Defines core socket functions and constants.
#include <time.h>
#include <unistd.h>

#define PORT 8080
#define TIMEOUT 1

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
  int sock_fd, packet_size;
  double inter_packet_delay;
  char server_ip[INET_ADDRSTRLEN];
  struct Packet packet;

  struct sockaddr_in server_addr;
  socklen_t addr_len = sizeof(server_addr);
  double total_rtt = 0;
  int received_count = 0;

  //  input
  printf("Enter the number of packets to send: ");
  scanf("%d", &packet_size);
  printf("Enter inter packet delay (seconds): ");
  scanf("%lf", &inter_packet_delay);
  printf("Enter server IP Address");
  scanf("%s", server_ip);

  if (packet_size < 0) {
    printf("Invalid input, packet size must be greater than 0");
    return EXIT_FAILURE;
  }

  if (inter_packet_delay <= 0) {
    printf("Invalid input, inter packet delay must be greater than or equal to "
           "zero");
    return EXIT_FAILURE;
  }

  sock_fd = socket(AF_INET, SOCK_DGRAM, 0);

  if (socket < 0) {
    perror("Socket creation failed");
    exit(EXIT_FAILURE);
  }

  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(PORT);

  if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
    perror("Invalid server IP address");
    close(sock_fd);
    exit(EXIT_FAILURE);
  }

  // connect to server
  if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    perror("Connection failed");
    exit(EXIT_FAILURE);
  }

  struct timeval timeout = {TIMEOUT, 0};

  setsockopt(sock_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

  for (int i = 0; i < packet_size; i++) {
    packet.sequence_number = i;
    packet.time_stamp = get_curr_time();

    // send packet
    sendto(sock_fd, &packet, sizeof(packet), 0, (struct sockaddr *)&server_addr,
           addr_len);

    struct Packet received_packet;

    int received_bytes =
        recvfrom(sock_fd, &received_packet, sizeof(received_packet), 0,
                 (struct sockaddr *)&server_addr, &addr_len);

    double received_time = get_curr_time();

    if (received_bytes < 0) {
      printf("Packet %d timeout!\n", i);
    } else {
      double rtt = received_time - packet.time_stamp;
      total_rtt += rtt;
      received_count++;
      printf("Packet %d: RTT = %.6f sec\n", i, rtt);
    }

    usleep(inter_packet_delay * 1e6);
  }

  if (received_count > 0) {
    printf("\nAverage RTT = %.6f sec\n", total_rtt / received_count);
  } else {
    printf("\nNo packets were received!\n");
  }

  return 0;
}

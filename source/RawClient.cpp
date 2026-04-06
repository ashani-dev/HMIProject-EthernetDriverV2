#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>

#define PORT 8001

int main() {
  int sock = 0;
  struct sockaddr_in serv_addr;
  const char *hello = "Hello from client";
  char buffer[1024];
  // Create socket
  sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock < 0) {
    std::cerr << "Socket creation error" << std::endl;
    return -1;
  }

  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(PORT);

  // Convert IPv4 and IPv6 addresses from text to binary
  if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
    std::cerr << "Invalid address/ Address not supported" << std::endl;
    return -1;
  }

  // Connect to server
  if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    std::cerr << "Connection Failed" << std::endl;
    return -1;
  }

  // Send data
  send(sock, hello, strlen(hello), 0);
  std::cout << "Message sent" << std::endl;
  // receive the response from server
  ssize_t bytes_received = recv(sock, buffer, 1023, 0);
    if (bytes_received == -1) {
        std::cout << "Error receiving data";
        exit(EXIT_FAILURE);
    } else if (bytes_received == 0) {
        std::cout << "Server closed the connection.\n";
    } else {
        buffer[bytes_received] = '\0'; // Null-terminate the received data
        std::cout << "Received: " << buffer << std::endl;
    }
  // Close socket
  close(sock);
  return 0;
}

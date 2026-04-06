#include <tcpudp.h>

ClientSocket::ClientSocket(bool ipv4, bool tcp, int port, char* address, int timeout, bool UOR, packet_callback cbak)
{
//  assert for checking all inputs. 
assert(ipv4 == 0 || ipv4 == 1 ); // check ip version
assert(tcp == 0 || tcp == 1 );  // check tcp udp
assert(port >= 0 || port <= 65535 ); // check port number
this->error =  "No Error";
this->fcallback_packet = cbak;
this->ipv4 = ipv4;
this->tcp = tcp;
this->port = port;
this->timeout = timeout;
//fcallback_packet = nullptr;
memcpy(this->caddress, address,40);
}


ErrorWarning ClientSocket::Connect()
{



// load the proper ip version and tcp udp type 
this->ipver = (this->ipv4 == 0) ? AF_INET6 : AF_INET;
this->tcudp = (this->tcp == 0) ? SOCK_DGRAM : SOCK_STREAM;

if (ipv4)
{
  this->serv_addr.sin_family = this->ipver;
  this->serv_addr.sin_port = htons(this->port);
}
else
{
  
  this->serv_addr6.sin6_family = this->ipver;
  this->serv_addr6.sin6_port = htons(this->port);

}
this->sock = 0;

//attempt to resolve the address. 
// according to address type, it depends how many bytes are copied from the address pointer.
// for ipv4 it is 15, and for ipv6 it is 39.

this->copybuffer = (this->ipv4 == 0) ? 40 : 16;
memcpy(this->address, this->caddress, this->copybuffer);
//this->address[this->copybuffer]= '\0'; // Null-terminate


// Convert IPv4 and IPv6 addresses from text to binary for both ipv4 and v6
if (this->ipv4)
  {
    if (inet_pton(this->ipver, this->address, &this->serv_addr.sin_addr) <= 0) {
      //std::cerr << "Invalid IP 4 address/ Address not supported : " << strerror(errno) << std::endl;
      this->error = "Invalid IP 4 address/ Address not supported : " + std::string(strerror(errno));
      return ErrorWarning::CommDriverError;
  }
}
else
  {
    if (inet_pton(this->ipver, this->address, &this->serv_addr6.sin6_addr) <= 0) {
      this->error =  "Invalid IP 6 address/ Address not supported : " + std::string(strerror(errno));
      return ErrorWarning::CommDriverError;

  }
}
// create the socket with tcp/udp  ip version
this->sock = socket(this->ipver, this->tcudp, 0);

if (this->sock < 0) {
    this->error =  "Socket creation error: " + std::string(strerror(errno));
    return ErrorWarning::CommDriverError;
  }
  

    // Connect to server only in case of tcp as udp is connectionless
  if (tcp)
    {
    if(ipv4)
    {
    if (connect(this->sock, (struct sockaddr *)&this->serv_addr, sizeof(this->serv_addr)) < 0) {
      this->error =  "TCP IP 4 Connection Failed with error: " + std::string(strerror(errno));
      return ErrorWarning::CommDriverError;
    }
    }
    else
    {
    if (connect(this->sock, (struct sockaddr *)&this->serv_addr6, sizeof(this->serv_addr6)) < 0) {
      this->error =  "TCP IP 6 Connection Failed with error: " + std::string(strerror(errno));
      return ErrorWarning::CommDriverError;
    }    
    }
    }
 //this->error += std::to_string(this->sock);   
 //this->error =  "No Error";
return ErrorWarning::OK;
}
ErrorWarning ClientSocket::Disconnect() {

        shutdown(this->sock, SHUT_RDWR); // send FIN
        close(this->sock);               // release fd
        return ErrorWarning::OK;  
}       
 

ErrorWarning ClientSocket::SendBytes(char* data, int sendlength)
{// this function will only send the data using tcp, udp, ip 4, 6 and will not wait for any return message.
  this->error =  "No Error";
  ssize_t bytesSent = 0;
  if(this->tcudp == SOCK_STREAM)
  {
    // Send data in tcp protocol
    bytesSent = send(this->sock, data, sendlength, 0);
    this->error += " bytes sent using tcp";
    //std::cout << "TCP Message sent" << std::endl;
  }
  if(this->tcudp == SOCK_DGRAM)
  {
    // Send data in udp protocol
    if (this->ipver == AF_INET)
    {
    bytesSent = sendto(this->sock, data, sendlength, 0,
                               (const sockaddr*)&this->serv_addr, sizeof(this->serv_addr));
                               this->error += " bytes sent using udp ipv4";
    }
    if (this->ipver == AF_INET6)
    {
    bytesSent = sendto(this->sock, data, sendlength, 0,
                               (const sockaddr*)&this->serv_addr6, sizeof(this->serv_addr6));
                               this->error += " bytes sent using udp ip v6";
    }
    
  }
  
  if (bytesSent!= sendlength)
  {
  this->error += " data sending failed with error" + std::string(strerror(errno));
  //this->error += ", " + sendlength + std::string(strerror(errno));
  close(this->sock);
  buffer.resize(0); 
  return ErrorWarning::CommDriverError;
  }
  this->error =  "No Error";
  return ErrorWarning::OK; // return success  

}
ErrorWarning ClientSocket::RecvBytes(int receivelength)
{
// this function only receives bytes once. and returns the data back through whole packet callback function.
// if we want to receive using optimized read, then this function can be deployed through a seperate thread.

// receive the data and return via callback.
  
  
  ssize_t bytes_received = 0;
  buffer.resize(receivelength);
  if(this->tcudp == SOCK_STREAM)
  {
    // Receive data in tcp protocol
    bytes_received = recv(this->sock, this->buffer.data(), receivelength, 0);
    this->error += std::to_string(this->sock);
    //std::cout << "TCP Message sent" << std::endl;
  }
  if(this->tcudp == SOCK_DGRAM)
  {
    // Receive data in udp protocol
    if (this->ipver == AF_INET)
    {
    socklen_t serv_addr_len = sizeof(this->serv_addr);
    bytes_received = recvfrom(this->sock, this->buffer.data(), receivelength, 0,
                                      (struct sockaddr*)&this->serv_addr, &serv_addr_len);
                                      this->error += " attempting receive in udp ip 4 ";
 
    }
    if (this->ipver == AF_INET6)
    {
    socklen_t serv_addr_len6 = sizeof(this->serv_addr6);
    bytes_received = recvfrom(this->sock, this->buffer.data(), receivelength, 0,
                                      (struct sockaddr*)&this->serv_addr6, &serv_addr_len6);
                                      this->error += " attempting receive in udp ip 6 ";
    }
    
  }
  


 



  // receive the response from server
    if (bytes_received == -1) {
        this->error += " Error receiving data "+ std::string(strerror(errno));
        close(this->sock);
        return ErrorWarning::CommDriverError;
        //exit(EXIT_FAILURE);
    } else if (bytes_received == 0) {
        this->error =  "Server closed the connection " + std::string(strerror(errno));
        close(this->sock);
        return ErrorWarning::CommDriverError;

    } else {
        this->buffer.insert(this->buffer.end(), '\0'); // Null-terminate the received data
        //buffer[bytes_received] = '\0'; // Null-terminate the received data
        this->error =  "No Error"; 
        //<< this->buffer.data() << std::endl;
    }
  // check if incoming buffer matches response data length.
  
  
  // Engage the callback for the whole packet of the return message.
  // execute callback until return is 1 , the protocol can just terminate the call back and remove the buffer in case of any faulty data.
 this->fcallback_packet(this->buffer.data(), size_t(bytes_received));
 // clear the buffer
 this->buffer.resize(0);
 return ErrorWarning::OK;
 

}
ErrorWarning ClientSocket::SendAndRecvPackets(char* data, int sendlength, int receivelength)
{
ErrorWarning status;
status = ClientSocket::SendBytes(data,sendlength); // send the data

if (status != ErrorWarning::OK)
    return ErrorWarning::CommDriverError;
if (useOptimizedRead)
    {
    // we should run the receive function and callback on a seperate thread here. only once.
    recvThread = std::thread([this, receivelength]() {
        statusr = this->RecvBytes(receivelength);
        
    });
    if (recvThread.joinable()) 
    {
        recvThread.join(); // wait for completion
    }
    status = statusr;
    //std::thread(&ClientSocket::RecvBytes(receivelength), this).detach();
    }
    
else
    {
    status = ClientSocket::RecvBytes(receivelength); 
    // run the receive function and callback in a blocking manner.
    }
return status;
 
}
ErrorWarning ClientSocket::SendRecvBytes(char* data, int sendlength, int receivelength)
{
// this single function will send and receive data using tcp or udp ip v4 v6

  this->error =  "No Error";
  //usePacketCallBack = false; // As long as you are using the old style function, you may not use the packet callback;
  
  // initialize the vector with the expected response value
  buffer.resize(receivelength); 
  ssize_t bytesSent = 0;
  if(this->tcudp == SOCK_STREAM)
  {
    // Send data in tcp protocol
    bytesSent = send(this->sock, data, sendlength, 0);
    //std::cout << "TCP Message sent" << std::endl;
  }
  if(this->tcudp == SOCK_DGRAM)
  {
    // Send data in udp protocol
    if (this->ipver == AF_INET)
    {
    bytesSent = sendto(this->sock, data, sendlength, 0,
                               (const sockaddr*)&this->serv_addr, sizeof(this->serv_addr));
    }
    if (this->ipver == AF_INET6)
    {
    bytesSent = sendto(this->sock, data, sendlength, 0,
                               (const sockaddr*)&this->serv_addr6, sizeof(this->serv_addr6));
    }
    
  }
  
  if (bytesSent!= sendlength)
  {
  this->error =  "Data sending Failed with error: " + std::string(strerror(errno));
  close(this->sock);
  buffer.resize(0); 
  return ErrorWarning::CommDriverError;
  }
  

  // receive the data and return via callback.
  
  
  ssize_t bytes_received = 0;
  if(this->tcudp == SOCK_STREAM)
  {
    // Send data in tcp protocol
    bytes_received = recv(this->sock, this->buffer.data(), receivelength, 0);
    //std::cout << "TCP Message sent" << std::endl;
  }
  if(this->tcudp == SOCK_DGRAM)
  {
    // Send data in udp protocol
    if (this->ipver == AF_INET)
    {
    socklen_t serv_addr_len = sizeof(this->serv_addr);
    bytes_received = recvfrom(this->sock, this->buffer.data(), receivelength, 0,
                                      (struct sockaddr*)&this->serv_addr, &serv_addr_len);
 
    }
    if (this->ipver == AF_INET6)
    {
    socklen_t serv_addr_len6 = sizeof(this->serv_addr6);
    bytes_received = recvfrom(this->sock, this->buffer.data(), receivelength, 0,
                                      (struct sockaddr*)&this->serv_addr6, &serv_addr_len6);
    }
    
  }
  


 



  // receive the response from server
    if (bytes_received == -1) {
        this->error = "Error receiving data "+ std::string(strerror(errno));
        close(this->sock);
        return ErrorWarning::CommDriverError;
        //exit(EXIT_FAILURE);
    } else if (bytes_received == 0) {
        this->error =  "Server closed the connection " + std::string(strerror(errno));
        close(this->sock);
        return ErrorWarning::CommDriverError;

    } else {
        this->buffer.insert(this->buffer.end(), '\0'); // Null-terminate the received data
        //buffer[bytes_received] = '\0'; // Null-terminate the received data
        this->error =  "No Error"; 
        //<< this->buffer.data() << std::endl;
    }
  // check if incoming buffer matches response data length.
  
  
  // Engage the callback for each byte in return message.
  // this structure is made to reject faulty data/ malicious code at protocol layer, as soon as it is detected.
  int callback_return = 0;
  int i = 0;
  while ((callback_return == 0) && (i < receivelength))
  {
  // execute callback until return is 1 , the protocol can just terminate the call back and remove the buffer in case of any faulty data.
  callback_return = this->fcallback(char(this->buffer[i]));
  i++;
  }
 // clear the buffer
 this->buffer.resize(0);
 return ErrorWarning::OK;
 }
 
 
std::string ClientSocket::geterror(void)
{
return this->error;
}
 
 
 
ClientSocket::~ClientSocket()
{ //destructor
  // Close socket
  //close(this->sock);
  this->sock = 0 ;
  this->ipver= 0 ;
  this->tcudp= 0 ; 
  this->copybuffer= 0 ;
  memset(this->address, 0, 40);
  this->buffer.resize(0); 
  
  //return 0;
}







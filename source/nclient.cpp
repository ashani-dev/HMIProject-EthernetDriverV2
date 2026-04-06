

#include <iostream>
#include "tcpudp.h"


int rcallback(const char* response, size_t size)
{
std::cout << "The Return Data is: " << response << " and the number of charecters are: "<< int(size) << std::endl;

return 0;
}


void delay(void)
{
int x = 0;
for (int i = 0; i <= 1000000000; i++)
{
x++;
}
}

int main()
{
char address[] = "127.0.0.1";
//char address[] = "627.450.0.1";

ClientSocket  MySock(true, true, 8001, address,5000,true, &rcallback);
MySock.Connect();
std::cout << "Socket Creation command given, the status is: ";
std::cout << MySock.geterror() << std::endl;
delay();
char msg[] = "Hello from n client ";
//MySock.SendBytes(msg,20);

//MySock.SendRecvBytes(msg,20,28);
MySock.SendAndRecvPackets(msg,20,28);
//delay();
std::cout << MySock.geterror() << std::endl;
} 

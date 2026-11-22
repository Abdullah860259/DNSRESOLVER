#include <iostream>
#include <WinSock2.h>

using namespace std;

int main()
{
    WSAData wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0)
    {
        cout << "Initialization failed of " << endl;
    }
    else
    {
        cout << "Initialization done " << endl;
    }
    
    return 0;
}

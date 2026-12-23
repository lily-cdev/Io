#include <net.h>
#ifdef __unix__
	#include <arpa/inet.h>
	#include <sys/socket.h>
	#include <sys/select.h>
	#include <netinet/in.h>
	#include <netinet/tcp.h>
	#include <unistd.h>
	#include <signal.h>
	#include <fcntl.h>
	typedef int Socket;
	#define INVALID_SOCKET -1
	#define close_socket close 
#else
	#include <winsock2.h>
	#include <ws2tcpip.h>
	#define close_socket closesocket
	typedef SOCKET Socket;
#endif

#define chosen_port 1776

Socket Listener = INVALID_SOCKET;
Socket TCP = INVALID_SOCKET;
Socket UDP = INVALID_SOCKET;

bool Net_Init() {
	#ifdef __unix__
		signal(SIGPIPE, SIG_IGN);
		return true;
	#else
		WSADATA Wsa;
		return WSAStartup(MAKEWORD(2, 2), &Wsa) == 0;
	#endif
}

void Send_UDP() {
}

bool Send_TCP(char* Data, int Size) {
	while (Size > 0) {
		int Sent = send(TCP, Data, Size, 0);
		if (Sent <= 0) {
			return false;
		}
		Data += Sent;
		Size -= Sent;
	}
	return true;
}

void Recieve_UDP() {

}

bool Recieve_TCP(char* Data, int Size) {
	while (Size > 0) {
		int Recieved = recv(TCP, Data, Size, 0);
		if (Recieved <= 0) {
			return false;
		}
		Data += Recieved;
		Size -= Recieved;
	}
	return true;
}

void Close(Socket* Subsocket) {
	if (*Subsocket != INVALID_SOCKET) {
		close_socket(*Subsocket);
	}
	*Subsocket = INVALID_SOCKET;
}

void Net_Close() {
	Close(&Listener);
	Close(&TCP);
	Close(&UDP);
}

void Set_Blocking(Socket Subsocket, bool Blocking) {
	#ifdef __unix__
		int Flags = fcntl(Subsocket, F_GETFL, 0);
		fcntl(Subsocket, F_SETFL, Blocking ? (Flags & ~O_NONBLOCK) : (Flags | O_NONBLOCK));
	#else
		u_long Mode = !Blocking;
		ioctlsocket(Subsocket, FIONBIO, &Mode);
	#endif
}

bool Start_Host() {
	Net_Close();
	Listener = socket(AF_INET, SOCK_STREAM, 0);
	UDP = socket(AF_INET, SOCK_DGRAM, 0);
	if (Listener == INVALID_SOCKET || UDP == INVALID_SOCKET) {
		return false;
	}
	struct sockaddr_in Address = { .sin_family = AF_INET, .sin_port = htons(chosen_port) };
	Address.sin_addr.s_addr = htonl(INADDR_ANY);
	#ifdef __unix__
		int Yes = 1;
		setsockopt(Listener, SOL_SOCKET, SO_REUSEADDR, &Yes, sizeof(Yes));
	#endif
	if (bind(Listener, (struct sockaddr*)&Address, sizeof(Address)) != 0 || bind(UDP, (struct sockaddr*)&Address, sizeof(Address)) != 0 || listen(Listener, 1) != 0) {
		return false;
	}
	Set_Blocking(Listener, false);
	Set_Blocking(UDP, false);
	return true;
}
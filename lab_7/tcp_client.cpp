#include <iostream>
#include <string>
#include <WS2tcpip.h>
#include <windows.h>
#include <cstdlib>
#include <thread>
#include <chrono>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main() {
    system("start \"\" \"lab_7_tcp_server.exe\"");
    this_thread::sleep_for(chrono::milliseconds(500));

    string ipAddress = "127.0.0.1";
    int port = 54000;

    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        cerr << "Can't start Winsock" << endl;
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        cerr << "Can't create socket, Err #" << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in hint;
    hint.sin_family = AF_INET;
    hint.sin_port = htons(port);
    inet_pton(AF_INET, ipAddress.c_str(), &hint.sin_addr);

    if (connect(sock, (sockaddr*)&hint, sizeof(hint)) == SOCKET_ERROR) {
        cerr << "Can't connect to server, Err #" << WSAGetLastError() << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Connected to TCP server." << endl;
    cout << "Exit conditions: command 'exit' or 10s timeout." << endl;

    char buf[4096];
    string userInput;
    HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);

    while (true) {
        cout << "> ";

        if (WaitForSingleObject(hStdin, 10000) == WAIT_TIMEOUT) {
            cout << "\nTimeout (10s). Client stopping." << endl;
            break;
        }

        getline(cin, userInput);
        if (userInput.empty()) continue;

        int sendResult = send(sock, userInput.c_str(), userInput.size() + 1, 0);
        if (sendResult == SOCKET_ERROR) {
            cerr << "Send failed" << endl;
            break;
        }

        ZeroMemory(buf, 4096);
        int bytesReceived = recv(sock, buf, 4096, 0);
        if (bytesReceived > 0) {
            cout << "SERVER> " << string(buf, 0, bytesReceived) << endl;
        }

        if (userInput == "exit") {
            cout << "Exit command sent. Client stopping." << endl;
            break;
        }
    }

    closesocket(sock);
    WSACleanup();
    system("pause");
    return 0;
}
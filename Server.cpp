#include <winsock2.h>
#include <iostream>
#include <fstream>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

bool recvAll(SOCKET s, char* buffer, int length) {
    int total = 0;
    while (total < length) {
        int received = recv(s, buffer + total, length - total, 0);
        if (received <= 0) {
            return false;
        }
        total += received;
    }
    return true;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cout << "socket() failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5001);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "bind() failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 1) == SOCKET_ERROR) {
        cout << "listen() failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server waiting for connection...\n";

    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET) {
            cout << "accept() failed\n";
            continue;
        }

        cout << "Client connected\n";

        int parts = 0;
        int fileSize = 0;

        if (!recvAll(clientSocket, (char*)&parts, sizeof(parts))) {
            cout << "Failed to receive parts count\n";
            closesocket(clientSocket);
            continue;
        }

        if (!recvAll(clientSocket, (char*)&fileSize, sizeof(fileSize))) {
            cout << "Failed to receive file size\n";
            closesocket(clientSocket);
            continue;
        }

        cout << "Parts count: " << parts << endl;
        cout << "File size: " << fileSize << " bytes\n";

        ofstream outFile("received_fragmented.txt", ios::binary);
        if (!outFile.is_open()) {
            cout << "Cannot create output file\n";
            closesocket(clientSocket);
            continue;
        }

        int totalReceived = 0;

        for (int i = 0; i < parts; i++) {
            int chunkSize = 0;

            if (!recvAll(clientSocket, (char*)&chunkSize, sizeof(chunkSize))) {
                cout << "Failed to receive chunk size\n";
                outFile.close();
                closesocket(clientSocket);
                goto next_client;
            }

            char* buffer = new char[chunkSize];

            if (!recvAll(clientSocket, buffer, chunkSize)) {
                cout << "Failed to receive chunk data\n";
                delete[] buffer;
                outFile.close();
                closesocket(clientSocket);
                goto next_client;
            }

            outFile.write(buffer, chunkSize);
            totalReceived += chunkSize;

            cout << "Received fragment " << (i + 1) << "/" << parts
                << ", size = " << chunkSize << " bytes\n";

            delete[] buffer;
        }

        outFile.close();
        closesocket(clientSocket);

        cout << "File received successfully in fragments\n";
        cout << "Total received: " << totalReceived << " bytes\n";

        system("notepad received_fragmented.txt");

    next_client:
        ;
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}



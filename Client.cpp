//#include <winsock2.h>
//#include <ws2tcpip.h>
//#include <iostream>
//#include <fstream>
//
//#pragma comment(lib, "Ws2_32.lib")
//
//using namespace std;
//
//bool sendAll(SOCKET s, const char* buffer, int length) {
//    int total = 0;
//    while (total < length) {
//        int sent = send(s, buffer + total, length - total, 0);
//        if (sent == SOCKET_ERROR || sent == 0) {
//            return false;
//        }
//        total += sent;
//    }
//    return true;
//}
//
//int main() {
//    WSADATA wsa;
//    int wsaResult = WSAStartup(MAKEWORD(2, 2), &wsa);
//    if (wsaResult != 0) {
//        cout << "WSAStartup failed\n";
//        return 1;
//    }
//
//    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
//    if (clientSocket == INVALID_SOCKET) {
//        cout << "socket() failed\n";
//        WSACleanup();
//        return 1;
//    }
//
//    sockaddr_in serverAddr;
//    serverAddr.sin_family = AF_INET;
//    serverAddr.sin_port = htons(5001);
//    
//    if (InetPtonA(AF_INET, "127.0.0.1", &serverAddr.sin_addr) != 1) {
//        cout << "Invalid address\n";
//        closesocket(clientSocket);
//        WSACleanup();
//        return 1;
//    }
//
//    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
//        cout << "connect() failed\n";
//        closesocket(clientSocket);
//        WSACleanup();
//        return 1;
//    }
//
//    ifstream inFile("test.txt", ios::binary | ios::ate);
//    if (!inFile.is_open()) {
//        cout << "Cannot open test.txt\n";
//        closesocket(clientSocket);
//        WSACleanup();
//        return 1;
//    }
//
//    int fileSize = (int)inFile.tellg();
//    inFile.seekg(0, ios::beg);
//
//    int parts = 66; // <- якщо треба, зміни на свої 2 останні цифри
//
//    if (parts <= 0 || parts > fileSize) {
//        parts = 1;
//    }
//
//    int baseChunkSize = fileSize / parts;
//    int remainder = fileSize % parts;
//
//    if (!sendAll(clientSocket, (char*)&parts, sizeof(parts))) {
//        cout << "Failed to send parts count\n";
//        inFile.close();
//        closesocket(clientSocket);
//        WSACleanup();
//        return 1;
//    }
//
//    if (!sendAll(clientSocket, (char*)&fileSize, sizeof(fileSize))) {
//        cout << "Failed to send file size\n";
//        inFile.close();
//        closesocket(clientSocket);
//        WSACleanup();
//        return 1;
//    }
//
//    for (int i = 0; i < parts; i++) {
//        int currentChunkSize = baseChunkSize;
//
//        if (i == parts - 1) {
//            currentChunkSize += remainder;
//        }
//
//        if (currentChunkSize == 0) {
//            currentChunkSize = 1;
//        }
//
//        char* buffer = new char[currentChunkSize];
//        inFile.read(buffer, currentChunkSize);
//
//        int bytesRead = (int)inFile.gcount();
//
//        if (!sendAll(clientSocket, (char*)&bytesRead, sizeof(bytesRead))) {
//            cout << "Failed to send chunk size\n";
//            delete[] buffer;
//            inFile.close();
//            closesocket(clientSocket);
//            WSACleanup();
//            return 1;
//        }
//
//        if (!sendAll(clientSocket, buffer, bytesRead)) {
//            cout << "Failed to send chunk data\n";
//            delete[] buffer;
//            inFile.close();
//            closesocket(clientSocket);
//            WSACleanup();
//            return 1;
//        }
//
//        cout << "Sent fragment " << (i + 1) << "/" << parts
//            << ", size = " << bytesRead << " bytes\n";
//
//        delete[] buffer;
//    }
//
//    inFile.close();
//    closesocket(clientSocket);
//    WSACleanup();
//
//    cout << "File sent successfully in fragments\n";
//    return 0;
//}

//---------------2

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <vector>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "socket() failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(12345);

    if (InetPtonA(AF_INET, "127.0.0.1", &serverAddr.sin_addr) != 1) {
        cout << "Invalid IP address\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "connect() failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    ifstream inFile("test.txt", ios::binary);
    if (!inFile.is_open()) {
        cout << "Cannot open test.txt\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    vector<char> fileData((istreambuf_iterator<char>(inFile)), istreambuf_iterator<char>());
    inFile.close();

    int parts = 66; // заміни на свої 2 останні цифри заліковки
    if (parts <= 0) parts = 1;

    int totalSize = (int)fileData.size();
    int partSize = totalSize / parts;
    int remainder = totalSize % parts;

    int offset = 0;

    for (int i = 0; i < parts; i++) {
        int currentPartSize = partSize;

        if (i == parts - 1)
            currentPartSize += remainder;

        if (currentPartSize > 0) {
            int sent = send(clientSocket, fileData.data() + offset, currentPartSize, 0);
            if (sent == SOCKET_ERROR) {
                cout << "send() failed on fragment " << i + 1 << endl;
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            cout << "Fragment " << i + 1 << " sent, size = " << currentPartSize << " bytes\n";
            offset += currentPartSize;
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "All fragments sent successfully\n";
    return 0;
}
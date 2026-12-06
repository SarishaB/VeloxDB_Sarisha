#include <iostream>    
#include <cstring>  
#include <string>   
#include <unistd.h>     
#include <sys/socket.h> 
#include <netinet/in.h>  
#include <arpa/inet.h> 
#include <cstdint>
#include <cerrno>  
using namespace std;

ssize_t write_all(int fd, const void* buffer, size_t n) {
    size_t bytes_written = 0;
    const char* x = static_cast<const char*> (buffer);
    while (bytes_written < n) {
        size_t left = n - bytes_written;
        ssize_t output = write(fd, x + bytes_written, left);
        if (output > 0) 
            bytes_written += output;
        else if (output == -1) {
            if (errno == EINTR) 
                continue;
            return -1;
        }
        else 
            return -1;
    }
    return bytes_written;
}

ssize_t read_all(int fd, void* buffer, size_t n) {
    size_t bytes_read = 0;
    char* x = static_cast<char*> (buffer);
    while (bytes_read < n) {
        size_t left = n - bytes_read;
        ssize_t output = read(fd, x + bytes_read, left);
        if (output > 0) 
            bytes_read += output;
        else if (output == 0) 
            return -1; 
        else {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
    }
    return bytes_read;
}

int main() {
    int client_s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_port = htons(1234);
    inet_pton(AF_INET, "127.0.0.1", &destination.sin_addr);
    if (connect(client_s, (struct sockaddr*)&destination, sizeof(destination)) < 0) {
        perror("Could not connect");
        close(client_s);
        return 1;
    }
    while (true) {
        string send;
        cin >> send;
        uint32_t len = send.size();
        char header[4];
        header[0] = len & 0xFF;
        header[1] = (len >> 8) & 0xFF;
        header[2] = (len >> 16) & 0xFF;
        header[3] = (len >> 24) & 0xFF; 
        if (write_all(client_s, header, 4) == -1 || write_all(client_s, send.data(), len) == -1) 
            break;
        char response_header[4];
        if (read_all(client_s, response_header, 4) == -1) {
            cout << "Error in reading response header\n";
            close(client_s);
            return 1;
        }
        uint32_t response_len = (unsigned char)response_header[0] | ((unsigned char)response_header[1] << 8) | ((unsigned char)response_header[2] << 16) |((unsigned char)response_header[3] << 24);
        string response(response_len, '\0');
        if (read_all(client_s, response.data(), response_len) == -1) {
            cout << "Error in reading response payload\n";
            close(client_s);
            return 1;
        }
        cout << "Server response: " << response << endl;
    }
    close(client_s);
    return 0;
}


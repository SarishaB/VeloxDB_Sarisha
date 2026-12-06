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

bool one_request(int client_descriptor) {
    char header[4];
    if (read_all(client_descriptor, header, 4) == -1) 
        return false;
    uint32_t len = (unsigned char)header[0] | ((unsigned char)header[1] << 8) | ((unsigned char)header[2] << 16) | ((unsigned char)header[3] << 24);
    string received(len, '\0');
    if (read_all(client_descriptor, received.data(), len) == -1) 
        return false;
    cout << "Message received: " << received << endl;
    string reply;
    cin >> reply;
    uint32_t length = reply.size();
    char reply_header[4];
    reply_header[0] = length & 0xFF;
    reply_header[1] = (length >> 8) & 0xFF;
    reply_header[2] = (length >> 16) & 0xFF;
    reply_header[3] = (length >> 24) & 0xFF;
    if (write_all(client_descriptor, reply_header, 4) == -1) 
        return false;
    if (write_all(client_descriptor, reply.data(), length) == -1) 
        return false;
    cout << "Reply sent: " << reply << endl;
    return true;
}

int main() {
    int socket_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    int setting_value = 1;
    setsockopt(socket_descriptor, SOL_SOCKET, SO_REUSEADDR, &setting_value, sizeof(setting_value));
    sockaddr_in s{};
    s.sin_family = AF_INET;
    s.sin_port = htons(1234);
    s.sin_addr.s_addr = INADDR_ANY;
    bind(socket_descriptor, (struct sockaddr*)&s, sizeof(s));
    listen(socket_descriptor, 10);
    while (true) {
        int client_descriptor = accept(socket_descriptor, nullptr, nullptr);
        cout << "Connected to client" << endl;
        while (one_request(client_descriptor)) {
        }
        close(client_descriptor);
    }
    close(socket_descriptor);
    return 0;
}
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <iostream>
#include <cstdlib>
#include <cstddef>
#include <iostream>

class ring_buffer {
    private:
        unsigned char* input;
        size_t capacity;
        size_t size;
        size_t head;
        size_t tail;
    public:
        ring_buffer(size_t c) {
            input = (unsigned char*)malloc(c);
            capacity = c;
            size = 0;
            head = 0;
            tail = 0;
        }

        bool push(const unsigned char* s, size_t n) {
            if (n > capacity - size) {
                cout << "Not enough space\n";
                return false;
            }
            for (size_t i = 0; i < n; i++) {
                input[tail] = s[i];
                tail = (tail + 1) % capacity;
                size++;
            }
            return true;
        }

        bool pop(size_t n) {
            if (n > size)
                return false;
            head = (head + n) % capacity;
            size -= n;
            return true;
        }

        bool peek(unsigned char* output, size_t n, size_t m = 0) {
            if (n + m > size)
                return false;
            for (size_t i = 0; i < n; i++) {
                size_t j = (head + i + m) % capacity;
                output[i] = input[j];
            }
            return true;
        }

        size_t get_size() {
            return size;
        }

        bool isEmpty() {
            if (size == 0)
                return true;
            return false;
        }

        bool isFull() {
            if (size == capacity)
                return true;
            return false;
        }

        size_t available_space() {
            return capacity - size;
        }

        ~ring_buffer() {
            free(input);
        }
};

#endif
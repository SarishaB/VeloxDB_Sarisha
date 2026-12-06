#include <iostream>
#include <cstdlib>
using namespace std;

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

        void push(unsigned char x) {
            if (isFull()) {
                cout << "Buffer is full\n";
                return;
            }
            input[tail] = x;
            tail = (tail + 1) % capacity;
            size++;
        }

        void pop() {
            if (size == 0)
                return;
            head = (head + 1) % capacity;
            size--;
        }

        void peek(size_t n) {
            for (size_t i = 0; i < n; i++) {
                size_t j = (head + i) % capacity;
                cout << input[j] << " ";
            }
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

        ~ring_buffer() {
            free(input);
        }
};

int main() {
    ring_buffer m(4);
    m.push('A');
    m.push('B');
    m.push('C');
    m.push('D');
    m.push('E');
    size_t x = m.get_size();
    cout << "Size: " << x << endl;
    m.pop();
    m.push('E');
    m.peek(4);
    return 0;
}
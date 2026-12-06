#include <iostream>
#include <cstdlib>
using namespace std;

class queue {
    private:
        unsigned char* input;
        size_t size;
        size_t capacity;
    public:
        queue() {
            input = NULL;
            size = 0;
            capacity = 0;
        }

        void push(unsigned char x) {
            if (size == capacity) {
                size_t newCapacity;
                if (capacity == 0)
                    newCapacity = 2;
                else
                    newCapacity = capacity * 2;
                unsigned char* temp = (unsigned char*)realloc(input, newCapacity);
                input = temp;
                capacity = newCapacity;
            }
            input[size++] = x;
        }

        void pop() {
            if (size == 0)
                return;
            for (size_t i = 1; i < size; i++) 
                input[i - 1] = input[i];
            size--;
        }
        /*
        Removing from the front is slow as the size of the byte buffer increases the time taken in total
        to shift each element to the previous element's position increases
        */

        void peek() {
            for (size_t i = 0; i < size; i++)
                cout << input[i] << " ";
        }

        size_t get_size() {
            return size;
        }

        ~queue() {
            free(input);
        }
};

int main() {
    queue q;
    q.push('A');
    q.push('B');
    q.push('C');
    size_t x = q.get_size();
    cout << "Size: " << x << endl;
    q.pop();
    cout << "Buffer: ";
    q.peek();
    return 0;
}
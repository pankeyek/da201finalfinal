#pragma once
#include <vector>
#include <cstdint>

using namespace std;

struct HeapEntry {
    double   priority;   // smaller = higher priority
    int      node;       // payload: airport id
    uint64_t seq;        // insertion order (tie-break)
};

class MinHeap {
public:
    bool   empty() const {
        return data_.empty();
    }
    size_t size()  const {
        return data_.size(); //i've always wondered why people write it this way if it's genuinely easier to just call .size() couple time in the main code
        //DRY?
        //either way who am I to disagree
    }

    void push(double priority, int node) {
        data_.push_back({priority, node, counter_++}); //adds the new element to the back of the vector
        bubbleUp(data_.size() - 1); //swaps it with its parents until the parent is finally smaller than the child
    }

    HeapEntry pop() {
        HeapEntry top  = data_.front(); //the most prioritized element
        HeapEntry last = data_.back(); //the least prioritized element
        data_.pop_back(); //destroy (NOT take it, just remove completely) DOES NOT RETURN ANYTHING AT ALL
        if (!data_.empty()) {
            data_[0] = last; //the MinHeap is now "broken"
            bubbleDown(0); //fix it by swapping the root with its children until both children are finally bigger than the parent
        }
        return top; //saved it in line 30, NOW we take it
    }

private:
    vector<HeapEntry> data_;
    uint64_t counter_ = 0;

    static bool less(const HeapEntry& a, const HeapEntry& b) {
        if (a.priority != b.priority) return a.priority < b.priority;
        return a.seq < b.seq; //if priorities are equal, insertion order matters
    }

    void bubbleUp(size_t i) {
        while (i > 0) { //until we reach the root cause then who do we swap with
            size_t parent = (i - 1) / 2; //if the element index is 13, then the parent is indexed at 6. 14 is also 6's child by that logic
            if (less(data_[i], data_[parent])) {
                HeapEntry temp = data_[i]; //save our element temporarily
                data_[i] = data_[parent];
                data_[parent] = temp; //naive swap
                //AI proposed some sliding down stuff at first, but I did not understand the motivation to complicate everything when the most normal naive swap is available
                i = parent; //now we become the parent, and next time we'll be compared to our ex-grandparent who will now be our parent.
            }
            else break;
        }
    }

    void bubbleDown(size_t i) {
        size_t n = data_.size();
        while (true) {
            size_t l = 2 * i + 1;
            size_t r = 2 * i + 2;
            size_t smallest;
            smallest = i;
            if (l < n && less(data_[l], data_[i])) {
                smallest = l;
            }
            if (r < n && less(data_[r], data_[smallest])) {
                smallest = r; //AI again proposed some mathematical function to just get the smallest out of l and r, but this seems safer
            }
            if (smallest == i) {
                break; //bruh how am I supposed to account for all these exceptions/danger cases
            }
            HeapEntry temp = data_[i];
            data_[i] = data_[smallest];
            data_[smallest] = temp; //just a normal swap, nothing special
            i = smallest; //we move on to the next element, nothing special
        }
    }
};

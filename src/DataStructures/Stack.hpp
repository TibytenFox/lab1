#pragma once
#include <stdexcept>

template <class U, class V>
struct Pair {
	U first;
	V second;

	Pair(const U& f, const V& s) : first(f), second(s) {}
};

template <class T>
class Stack {
public:
	Stack() = default;

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    ~Stack() {
        while (!empty()) {
            pop();
        }
    }

	void push(const T& value) {
        head = new Node(value, head);
    }

    void push(T&& value) {
        head = new Node(std::move(value), head);
    }

	void pop() {
        if (empty()) return;

        Node* old_head = head;
        head = head->prev;
        delete old_head;
    }

	T& top() {
		if (head == nullptr) throw std::runtime_error("Stack is empty");
		return head->value;
	}

	const T& top() const {
		if (head == nullptr) throw std::runtime_error("Stack is empty");
		return head->value;
	}

	bool empty() const noexcept {
		return (head == nullptr);
	}

private:
	struct Node {
        Node* prev;
        T value;

        Node(const T& value, Node* prev)
            : prev(prev), value(value) {}

        Node(T&& value, Node* prev)
            : prev(prev), value(std::move(value)) {}
    };

	Node* head = nullptr;
};
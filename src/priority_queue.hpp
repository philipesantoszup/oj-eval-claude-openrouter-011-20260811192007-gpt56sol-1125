#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct node {
		T value;
		node *left, *right;
		size_t rank;

		explicit node(const T &value) : value(value), left(nullptr), right(nullptr), rank(1) {}
	};

	node *root;
	size_t current_size;

	static size_t get_rank(node *p) {
		return p == nullptr ? 0 : p->rank;
	}

	static void swap_node(node *&a, node *&b) {
		node *tmp = a;
		a = b;
		b = tmp;
	}

	static node *meld(node *a, node *b, Compare &cmp) {
		if (a == nullptr) return b;
		if (b == nullptr) return a;

		if (cmp(a->value, b->value)) swap_node(a, b);
		node *new_right = meld(a->right, b, cmp);

		a->right = new_right;
		if (get_rank(a->left) < get_rank(a->right))
			swap_node(a->left, a->right);
		a->rank = get_rank(a->right) + 1;
		return a;
	}

	static void destroy(node *p) {
		while (p != nullptr) {
			if (p->left != nullptr) {
				node *next = p->left;
				p->left = next->right;
				next->right = p;
				p = next;
			} else {
				node *next = p->right;
				delete p;
				p = next;
			}
		}
	}

	struct clone_task {
		node *source;
		node **destination;
		clone_task *next;

		clone_task(node *source, node **destination, clone_task *next)
			: source(source), destination(destination), next(next) {}
	};

	static void destroy_tasks(clone_task *task) {
		while (task != nullptr) {
			clone_task *next = task->next;
			delete task;
			task = next;
		}
	}

	static node *clone(node *p) {
		node *result = nullptr;
		clone_task *tasks = nullptr;
		try {
			if (p != nullptr) tasks = new clone_task(p, &result, nullptr);
			while (tasks != nullptr) {
				clone_task *task = tasks;
				tasks = tasks->next;
				node *source = task->source;
				node **destination = task->destination;
				delete task;

				node *copied = new node(source->value);
				copied->rank = source->rank;
				*destination = copied;
				if (source->right != nullptr)
					tasks = new clone_task(source->right, &copied->right, tasks);
				if (source->left != nullptr)
					tasks = new clone_task(source->left, &copied->left, tasks);
			}
		} catch (...) {
			destroy_tasks(tasks);
			destroy(result);
			throw;
		}
		return result;
	}

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(nullptr), current_size(0) {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other)
		: root(clone(other.root)), current_size(other.current_size) {}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
		destroy(root);
	}

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		node *new_root = clone(other.root);
		destroy(root);
		root = new_root;
		current_size = other.current_size;
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
		if (empty()) throw container_is_empty();
		return root->value;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
		node *added = new node(e);
		try {
			Compare cmp;
			node *new_root = meld(root, added, cmp);
			root = new_root;
			++current_size;
		} catch (...) {
			delete added;
			throw runtime_error();
		}
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (empty()) throw container_is_empty();
		node *old_root = root;
		try {
			Compare cmp;
			node *new_root = meld(old_root->left, old_root->right, cmp);
			root = new_root;
			--current_size;
			delete old_root;
		} catch (...) {
			throw runtime_error();
		}
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
		return current_size;
	}

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const {
		return current_size == 0;
	}

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
		if (this == &other) return;
		try {
			Compare cmp;
			node *new_root = meld(root, other.root, cmp);
			root = new_root;
			current_size += other.current_size;
			other.root = nullptr;
			other.current_size = 0;
		} catch (...) {
			throw runtime_error();
		}
	}
};

}

#endif

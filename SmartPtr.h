#pragma once
#include <iostream>
#include <memory>
#include <algorithm>

template<typename T>
class SmartPtr {
private:
    T* ptr;
    size_t* refCount;

public:
    // Конструктор по умолчанию
    SmartPtr() : ptr(nullptr), refCount(new size_t(1)) {};

    // Конструктор с параметром
    explicit SmartPtr(T* rawPtr) : ptr(rawPtr), refCount(new size_t(1)) {};

    // Конструктор копирования
    SmartPtr(const SmartPtr& other) : ptr(other.ptr), refCount(other.refCount) {
        ++(*refCount);
    };

    // Деструктор
    ~SmartPtr() {
        if (ptr) {
            --(*refCount);
            if (*refCount == 0) {
                delete ptr;
                delete refCount;
            }
        }
    };

    // Оператор присваивания
    SmartPtr& operator=(const SmartPtr& other) {
        if (this != &other) {
            decreaseCount();
            ptr = other.ptr;
            refCount = other.refCount;
            ++(*refCount);
        }
        return *this;
    };

    // Операторы разыменования
    T& operator*() const {
        return *ptr;
    };

    T* operator->() const {
        return ptr;
    };

    // Метод для получения сырого указателя
    T* get() const {
        return ptr;
    };

    // Метод для сброса указателя
    void reset(T* rawPtr = nullptr) {
        decreaseCount();
        ptr = rawPtr;
        refCount = new size_t(1);
    };

    // Метод для обмена значениями
    void swap(SmartPtr& other) {
        std::swap(ptr, other.ptr);
        std::swap(refCount, other.refCount);
    };

    // Операторы сравнения
    bool operator==(const SmartPtr& other) const {
        return ptr == other.ptr;
    };

    bool operator!=(const SmartPtr& other) const {
        return ptr != other.ptr;
    };

private:
    void decreaseCount() {
        if (ptr) {
            --(*refCount);
            if (*refCount == 0) {
                delete ptr;
                delete refCount;
            }
        }
        ptr = nullptr;
        refCount = nullptr;
    }
};

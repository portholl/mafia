#pragma once
#include <iostream>
#include <memory>
#include <algorithm>
#include <mutex>

template<typename T>
class SmartPtr {
private:
    T* ptr;
    size_t* refCount;
    std::mutex mtx;

public:
    // Конструктор по умолчанию
    SmartPtr() : ptr(nullptr), refCount(new size_t(1)) {};

    // Конструктор с параметром
    explicit SmartPtr(T* rawPtr) : ptr(rawPtr), refCount(new size_t(1)) {};

    // Конструктор копирования
    SmartPtr(const SmartPtr& other) {
        std::lock_guard<std::mutex> lock(mtx);
        ptr = other.ptr;
        refCount = other.refCount;
        ++(*refCount);
    };

    // Деструктор
    ~SmartPtr() {
        std::lock_guard<std::mutex> lock(mtx);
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
            std::lock_guard<std::mutex> lock(mtx);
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

    size_t count_count(){
        return *refCount;
    };

    operator bool() const {
        return ptr != nullptr;
    }

private:
    void decreaseCount() {
        if (ptr) {
            std::lock_guard<std::mutex> lock(mtx);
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

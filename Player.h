#pragma once
#include <iostream>
#include <string>
#include <future>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <map>
#include <memory>
#include "SmartPtr.h"
#include "ActionCoroutine.h"
#include "Logger.h"

class Player{
protected:
    // Карта чатов: название чата -> SmartPtr на вектор сообщений
    std::string name;
    std::map<std::string, SmartPtr<std::vector<std::string>>> chatBuffers;
    std::map<std::string, int> chatOffsets;
    std::mutex mtx;
    // std::condition_variable cv; //уведомление ожидающих потоков
    bool isRunning;
    
    // Виртуальная функция для обработки сообщений
    virtual void processMessage(const std::string& chatName, const std::string& message) {
        std::cout << name + " Обработано сообщение в чате " + chatName + ": " + message + "\n";
    }

public:
    Player(std::string name, SmartPtr<std::vector<std::string>> generalChat) : name(name), isRunning(true) {
        // Создаем общий чат при инициализации
        chatBuffers["general"] = generalChat;
        chatOffsets["general"] = 0;
    }
    
    virtual ~Player() = default;
    
    // + нового чата
    void addChat(const std::string& chatName, SmartPtr<std::vector<std::string>> chat) {
        chatBuffers[chatName] = chat;
        chatOffsets[chatName] = 0;
    }

    std::string getName() const {
        return name;
    }
    
    // Отправка сообщения в конкретный чат
    void sendMessage(const std::string& chatName, const std::string& message) {
        if (chatBuffers.find(chatName) != chatBuffers.end()) {
            std::lock_guard<std::mutex> lock(mtx);
            chatBuffers[chatName]->push_back(message);
            Log( name + " send message to " + chatName + "  " + message + "\n");
            // cv.notify_all();
        }
    }
    
    // Отправка сообщения в общий чат
    void sendToGeneralChat(const std::string& message) {
        sendMessage("general", message);
    }
    
    // Чтение сообщения из чата
    std::string readMessage(const std::string& chatName) {
        if (chatBuffers.find(chatName) != chatBuffers.end()) {
            auto& messages = *chatBuffers[chatName];
            return messages[chatOffsets[chatName]++];
        }
        return "";
    }
    
    // Чтение сообщения из общего чата
    std::string readFromGeneralChat() {
        return readMessage("general");
    }
    
    void stop() {
        isRunning = false;
        std::lock_guard<std::mutex> lock(mtx);
        // cv.notify_all();
    }
    
    void startMessageProcessing() {
    try{
        while (isRunning) { 
            // std::cout << "start message\n";
            std::lock_guard<std::mutex> lock(mtx);
            
            // Обработка сообщений из обычных чатов
            for (auto& [chatName, chat] : chatBuffers) {
                while (chat->size() > chatOffsets[chatName]) {
                    std::string message = readMessage(chatName);
                    processMessage(chatName, message);
                }
            }
        }
    }
    
    catch (...){
        std::cerr << "Неизвестная критическая ошибка !" << std::endl;
        return;
    }
    }
};

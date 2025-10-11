#pragma once
#include "Player.h"

class PlayableCharacter : public Player {
protected:
    std::string status;      // "alive", "dead", "wounded", "protected"
    bool did_step;           // сделал ли ход в текущем раунде
    std::string role;        // роль игрока
    SmartPtr<std::vector<SmartPtr<PlayableCharacter>>> allPlayersCharacter;
    bool IsPerson;

public:
    PlayableCharacter(std::string name, SmartPtr<std::vector<std::string>> generalChat, std::string role = "civilian", bool IsPerson = false) 
        : Player(name, generalChat), status("alive"), did_step(false), role(role), IsPerson(IsPerson){
    }
    
    virtual ~PlayableCharacter() = default;
    // Проверка играбельности человека
    bool RealPlayer(){
        return IsPerson;
    }

    // Установка списка всех игроков
    void setAllPlayersCharacter(const SmartPtr<std::vector<SmartPtr<PlayableCharacter>>>& players) {
        std::lock_guard<std::mutex> lock(mtx);
        allPlayersCharacter = players;
        std::cout << name + " получил список из " + std::to_string(players->size()) + " игроков\n";
    }
    // Получение списка всех игроков
    SmartPtr<std::vector<SmartPtr<PlayableCharacter>>> getAllPlayersCharacter() {
        std::lock_guard<std::mutex> lock(mtx);
        return allPlayersCharacter;
    }

    // Голосование за другого игрока
    virtual std::string vote(const std::string& targetPlayer) {
        if (status != "alive") {
            std::cout << name + " не может голосовать, статус: " + status + "\n";
            return ""; 
        }
        
        if (did_step) {
            std::cout << name + " уже голосовал в этом раунде\n";
            return "";
        }
        
        std::cout << name + " голосует за " + targetPlayer + "\n";
        sendToGeneralChat("Голосую за " + targetPlayer);
        did_step = true;
        return targetPlayer;
    }
    
    // Сброс состояния для нового раунда
    virtual void resetForNewRound() {
        did_step = false;
        std::cout << name + " сбросил состояние для нового раунда\n";
    }
    
    // Установка статуса
    void setStatus(const std::string& newStatus) {
        status = newStatus;
        std::cout << name + " теперь имеет статус: " + status + "\n";
    }
    
    // Получение статуса
    std::string getStatus() const {
        return status;
    }
    
    // Проверка, сделал ли ход
    bool hasStepped() const {
        return did_step;
    }
    
    // Получение роли
    std::string getRole() const {
        return role;
    }
    
    // Установка роли
    void setRole(const std::string& newRole) {
        role = newRole;
        std::cout << name + " теперь имеет роль: " + role + "\n";
    }
    
    // Виртуальная функция для специальных действий (будет переопределена в наследниках)
    virtual void performSpecialAction() {
        std::cout << name + " выполняет базовое действие\n";
    }

    // Корутина для специального действия 
    virtual ActionCoroutine performSpecialActionCoroutine() {
        std::cout << name + " выполняет Корутина базовая \n";
        if (status == "dead" || did_step) {
            co_return;
        }
        did_step = true;        
        co_return;

    }
    
    // Обработка сообщений с учетом статуса
    void processMessage(const std::string& chatName, const std::string& message) override {
        if (status == "dead") {
            std::cout << name + " (мертвый) видит сообщение в чате " + chatName + ": " + message + "\n";
            return;
        }
        std::cout << name + " обработал сообщение в чате " + chatName + ": " + message + "\n";
    }

    void FinalStatistic() {
        
        // Форматируем вывод статистики
        Log("----------------------------------------");
        Log("Имя персонажа: " + name);
        Log("Статус: " + status);
        Log("Роль: " + role);
        Log("----------------------------------------");
    }
};

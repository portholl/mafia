#pragma once
#include "PlayableCharacter.h"
#include "ActionCoroutine.h"
#include <random>
#include <vector>
#include <ranges>

class Sheriff : public PlayableCharacter {
private:
    std::string lastChecked;
    bool hasChecked;
    bool hasKilled;

public:
    Sheriff(std::string name, 
           SmartPtr<std::vector<std::string>> generalChat,
           SmartPtr<std::vector<std::string>> sheriffChat, 
           bool IsPerson) 
        : PlayableCharacter(name, generalChat, "sheriff", IsPerson),
          lastChecked(""),
          hasChecked(false),
          hasKilled(false) 
    {
        addChat("sheriff", sheriffChat);
        std::cout << name + " присоединился к городу как шериф\n";
    }
    // Корутина для специального действия шерифа
    virtual ActionCoroutine performSpecialActionCoroutine() override {
        if (status == "dead" || did_step) {
            co_return;
        }
        
        std::cout << name + " (шериф) начинает выбор действия...\n";
        
        // Этап 1: Выбор типа действия (проверка или убийство)
        std::string actionType = chooseActionType();
        std::cout << name + " выбрал действие: " + actionType + "\n";
        // co_await std::suspend_always{};
        
        // Этап 2: Выбор цели
        std::string target = chooseTarget(actionType);
        if (target.empty()) {
            std::cout << name + " не выбрал цель, действие отменено\n";
            co_return;
        }
        std::cout << name + " выбрал цель: " + target + "\n";
        //// co_await std::suspend_always{};
        
        // Этап 3: Выполнение действия
        if (actionType == "check") {
            checkPlayer(target);
        } else if (actionType == "kill") {
            performKill(target);
        }
        
        did_step = true;
        // co_await std::suspend_always{};
        co_return;
    }

    // Проверить игрока (узнать его роль)
    void checkPlayer(const std::string& playerName) {
        if (hasChecked || hasKilled) {
            std::cout << "Шериф уже использовал действие в этот ход!\n";
            return;
        }
        hasChecked = true;
        std::cout << "Шериф " + getName() + " проверяет игрока " + playerName + "\n";

        auto& players = *getAllPlayersCharacter();
        auto it = std::find_if(players.begin(), players.end(),
            [&playerName](const SmartPtr<PlayableCharacter> player) {
                return player->getName() == playerName;
        });
        std::string res_role = (*it)->getRole();
        if (res_role != "mafia"){
            res_role = "civilian";
        }
        std::cout << "Шериф проверил игрока " + playerName + " он " + res_role +"\n";

        if (res_role == "mafia"){
            lastChecked = playerName;
        }
        else lastChecked = "";
    }
    
    // Убить игрока (подозреваемого в мафии)
    std::string killPlayer(const std::string& playerName) {
        if (hasChecked || hasKilled) {
            std::cout << "Шериф уже использовал действие в этот ход!\n";
            return "";
        }
        if (lastChecked == playerName){
            lastChecked = "";
            hasKilled = true;
            for (const auto& player : *getAllPlayersCharacter() | std::views::filter([this, playerName](const auto& player) {
                return ((player) && (player->getName() == playerName) && (player->getStatus() != "protected"));
            })) {
                player->setStatus("wounded");
                std::cout << "Шериф " + getName() + " убивает игрока " + playerName + "\n";
                return playerName;
            }            
        }
        else{
            checkPlayer(playerName);
        }
        return "";
    }

    // Сбросить действия для нового хода
    void resetActions() {
        hasChecked = false;
        hasKilled = false;
    }

    // Геттеры для состояния
    bool getHasChecked() const { return hasChecked; }
    bool getHasKilled() const { return hasKilled; }
    std::string getLastChecked() const { return lastChecked; }

    private:
    // Выбор типа действия (проверка или убийство)
    std::string chooseActionType() {
        if (RealPlayer()) {
            return realChooseActionType();
        } else {
            if (lastChecked == ""){
                return "check";
            }
            else{
                return "kill";
            }
        }
    }
    
    // Выбор цели для действия
    std::string chooseTarget(const std::string& actionType) {
        if (actionType == "check") {
            return chooseCheckTarget();
        } else if (actionType == "kill") {
            return chooseKillTarget();
        }
        return "";
    }
    
    
    // Выполнение убийства игрока
    void performKill(const std::string& target) {
        std::string result = killPlayer(target);
        if (!result.empty()) {
            sendMessage("sheriff", "Убит мафиозо: " + target);
        } else {
            sendMessage("sheriff", "Не удалось убить " + target + " - нет доказательств");
        }
    }
    
    // Выбор цели для проверки
    std::string chooseCheckTarget() {
        // Собираем список живых игроков, которых можно проверить
        std::vector<std::string> potentialTargets;
        
        for (const auto& player : *getAllPlayersCharacter() | std::views::filter([this](const auto& player) {
            return ((player) && (player->getStatus() != "dead"));
        })) {
            potentialTargets.push_back(player->getName());
        }
        
        if (potentialTargets.empty()) {
            std::cout << name + ": нет подходящих целей для проверки!\n";
            return "";
        }
        
        std::string target;
        if (RealPlayer()) {
            std::cout << "Выберите игрока для проверки:\n";
            for (auto v : potentialTargets) {
                std::cout << "  " << v << std::endl;
            }
            target = realChooseTarget(potentialTargets, "check");
        } else {
            target = chooseCheckTargetAI(potentialTargets);
        }
        
        return target;
    }
    
    // Выбор цели для убийства
    std::string chooseKillTarget() {
        // Может убить только ранее обнаруженного мафиозо
        if (lastChecked.empty()) {
            std::cout << name + ": нет обнаруженных мафиозо для убийства!\n";
            return "";
        }
        
        // Проверяем, что обнаруженный мафиозо еще жив
        auto& players = *getAllPlayersCharacter();
        auto it = std::find_if(players.begin(), players.end(),
            [this](const SmartPtr<PlayableCharacter> player) {
                return player->getName() == lastChecked;
            });
        
        if (it == players.end() || (*it)->getStatus() == "dead") {
            std::cout << name + ": обнаруженный мафиозо " << lastChecked << " уже мертв!\n";
            lastChecked = "";
            return "";
        }
        
        return lastChecked;
    }
    
   
    
    // Автоматический выбор цели для проверки
    std::string chooseCheckTargetAI(const std::vector<std::string>& potentialTargets) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, potentialTargets.size() - 1);
        
        return potentialTargets[dis(gen)];
    }
    
    // Интерактивный выбор типа действия для реального игрока
    std::string realChooseActionType() {
        while (true) {
            std::cout << name + " (шериф), выберите действие:\n";
            std::cout << "1. Проверить игрока (узнать роль)\n";
            if (!lastChecked.empty()) {
                std::cout << "2. Убить обнаруженного мафиозо (" << lastChecked << ")\n";
            }
            
            std::string choice;
            std::getline(std::cin, choice);
            
            if (choice == "1") {
                return "check";
            } else if (choice == "2" && !lastChecked.empty()) {
                return "kill";
            } else {
                std::cout << "Неверный выбор. Попробуйте снова. Введите 1 или 2\n";
            }
        }
    }
    
    // Интерактивный выбор цели для реального игрока
    std::string realChooseTarget(const std::vector<std::string>& potentialTargets, const std::string& actionType) {
        while (true) {
            std::cout << name + " (шериф), введите имя цели для " << 
                (actionType == "check" ? "проверки" : "убийства") << ": ";
            std::string target;
            std::getline(std::cin, target);
            
            target.erase(0, target.find_first_not_of(" \t"));
            target.erase(target.find_last_not_of(" \t") + 1);
            
            if (std::find(potentialTargets.begin(), potentialTargets.end(), target) != potentialTargets.end()) {
                return target;
            } else {
                std::cout << "Игрок '" << target << "' не найден или недоступен. Попробуйте снова.\n";
            }
        }
    }
    
    // Переопределяем сброс для нового раунда
    void resetForNewRound() override {
        PlayableCharacter::resetForNewRound();
        hasChecked = false;
        hasKilled = false;
        std::cout << name + " (шериф) готов к новому раунду" << 
            (lastChecked.empty() ? "" : ", обнаруженный мафиозо: " + lastChecked) << "\n";
    }
};
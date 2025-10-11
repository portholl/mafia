#pragma once
#include "PlayableCharacter.h"
#include "ActionCoroutine.h"
#include <random>
#include <vector>

class Mafia : public PlayableCharacter {

public:
    Mafia(std::string name, 
        SmartPtr<std::vector<std::string>> generalChat, 
        SmartPtr<std::vector<std::string>> mafiaChat, 
        bool IsPerson) 
        : PlayableCharacter(name, generalChat, "mafia", IsPerson)
    {
        
        // Добавляем чат мафии
        addChat("mafia", mafiaChat);
        std::cout << name + " присоединился к чату мафии\n";
    }
    
    // Корутина для специального действия мафии
    virtual ActionCoroutine performSpecialActionCoroutine() override {
        if (status == "dead" || did_step) {
            co_return;
        }
        
        std::cout << name + " (мафия) начинает выбор жертвы...\n";
        //
        // Этап 1: Выбор жертвы
        std::string target = chooseVictim();
        std::cout << name + " выбрал жертву: " + target + "\n";
        // co_await std::suspend_always{};
        
        // Этап 2: Голосование за убийство
        
        sendMessage("mafia", "Голосую за убийство: " + target);
        std::cout << name + " (мафия) проголосовал за убийство " + target + "\n";
        did_step = true;
        // co_await std::suspend_always{};
        co_return;
    }
    

private:
    // Функция для выбора жертвы с использованием allPlayers
    std::string chooseVictim() {
        // Получаем список всех игроков из базового класса
        if (getAllPlayersCharacter()->empty()) {
            std::cout << name + ": список игроков пуст!\n";
            return "";
        }
        std::cout <<getAllPlayersCharacter()->empty()<< "\n";
        std::vector<std::string> potentialVictims;
        auto players = getAllPlayersCharacter();
        if (!players || players->empty()) {  // Проверяем и указатель и размер
            std::cout << name + ": список игроков пуст или не инициализирован!\n";
            return "";
        }
        for (const auto& player : *getAllPlayersCharacter()) {
            if (!player) continue; 
            if (player && 
                (player.get() != this) && // Исключаем себя
                (player->getStatus() == "alive") && // Только живые
                (player->getRole() != "mafia") ){ // Только не мафия
                potentialVictims.push_back(player->getName());
            }
        }
        if (potentialVictims.empty()) {
            std::cout << name + ": нет подходящих жертв!\n";
            return "";
        }
        std::string victim;
        if (RealPlayer()){
            std::cout << "Нужно выбрать из: "<<std::endl;
            for (auto v : potentialVictims){
                std::cout << v << std::endl;
            }
            //std::getline(std::cin, victim);
            victim = realchooseVictim(victim);
        }
        else{
        // Случайный выбор из подходящих жертв
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, potentialVictims.size() - 1);
        
        victim = potentialVictims[dis(gen)];
        };
        return victim;
    }

    std::string realchooseVictim(std::string &victim){
        while (true) 
        {
            std::cout << name + " (мафия), введите имя жертвы: ";
            std::getline(std::cin, victim);
        
            // Убираем лишние пробелы
            victim.erase(0, victim.find_first_not_of(" \t"));
            victim.erase(victim.find_last_not_of(" \t") + 1);
        
            if (!victim.empty()) {
            // Проверяем, существует ли такой игрок
                bool playerExists = false;
                for (const auto& player : *getAllPlayersCharacter()) {
                    if (!player) continue; 
                    if (player && (player.get() != this) && // Исключаем себя
                    (player->getName() == victim) &&
                    (player->getStatus() != "dead") && // Только живые
                    (player->getRole() != "mafia") ){ // Только не мафия
                        playerExists = true;
                        break;
                    }
                }
                if (playerExists) {
                    return victim;
                } else {
                    std::cout << "Игрок '" << victim << "' не найден или мертв. Попробуйте снова.\n";
                }
        } else {
            std::cout << "Имя не может быть пустым. Попробуйте снова.\n";
        }
    }
    }
    
};
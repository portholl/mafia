#pragma once
#include "PlayableCharacter.h"
#include "ActionCoroutine.h"
#include <random>
#include <vector>

class Maniac : public PlayableCharacter {
public:
    Maniac(std::string name, 
        SmartPtr<std::vector<std::string>> generalChat, 
        SmartPtr<std::vector<std::string>> maniacChat, 
        bool IsPerson) 
        : PlayableCharacter(name, generalChat, "maniac", IsPerson)
    {
        // Добавляем чат маньяков
        addChat("maniac", maniacChat);
        std::cout << name + " присоединился к игре как маньяк\n";
    }

    // Корутина для специального действия маньяка
    virtual ActionCoroutine performSpecialActionCoroutine() override {
        if (status == "dead" || did_step) {
            co_return;
        }
        
        std::cout << name + " (маньяк) начинает выбор жертвы...\n";
        
        // Этап 1: Выбор жертвы
        std::string target = chooseVictim();
        std::cout << name + " выбрал жертву: " + target + "\n";
        // co_await std::suspend_always{};
        
        // Этап 2: Убийство жертвы
        sendMessage("maniac", "Убиваю: " + target);
        std::cout << name + " (маньяк) убивает " + target + "\n";
        
        // Выполняем убийство
        performKill(target);
        did_step = true;
        // co_await std::suspend_always{};
        
        co_return;
    }
    

private:
    // Функция для выбора жертвы
    std::string chooseVictim() {
        // Получаем список всех игроков из базового класса
        if (getAllPlayersCharacter()->empty()) {
            std::cout << name + ": список игроков пуст!\n";
            return "";
        }
        
        // Собираем список возможных жертв (живые игроки, кроме себя)
        std::vector<std::string> potentialVictims;
        
        for (const auto& player : *getAllPlayersCharacter()) {
            if (player && 
                player->getStatus() != "dead" && 
                player->getName() != getName()) { // Не убиваем себя
                potentialVictims.push_back(player->getName());
            }
        }
        
        if (potentialVictims.empty()) {
            std::cout << name + ": нет подходящих жертв!\n";
            return "";
        }
        
        std::string victim;
        if (RealPlayer()) {
            std::cout << "Нужно выбрать жертву из: " << std::endl;
            for (auto v : potentialVictims) {
                std::cout << v << std::endl;
            }
            victim = realChooseVictim(victim, potentialVictims);
        } else {
            // Автоматический выбор для бота
            victim = chooseVictimAI(potentialVictims);
        }
        
        return victim;
    }

    // Автоматический выбор жертвы для бота-маньяка
    std::string chooseVictimAI(const std::vector<std::string>& potentialVictims) {
        std::random_device rd;
        std::mt19937 gen(rd());

        // Случайный выбор из доступных жертв
        std::uniform_int_distribution<> dis(0, potentialVictims.size() - 1);
        std::string victim = potentialVictims[dis(gen)];
        
        std::cout << name + " выбрал жертву из " << potentialVictims.size() 
                  << " кандидатов: " << victim << "\n";
        return victim;
    }

    // Интерактивный выбор для реального игрока-маньяка
    std::string realChooseVictim(std::string &victim, const std::vector<std::string>& potentialVictims) {
        while (true) {
            std::cout << name + " (маньяк), введите имя жертвы: ";
            std::getline(std::cin, victim);
        
            // Убираем лишние пробелы
            victim.erase(0, victim.find_first_not_of(" \t"));
            victim.erase(victim.find_last_not_of(" \t") + 1);
        
            if (!victim.empty()) {
                // Проверяем, существует ли такой игрок и жив ли он
                bool playerExists = false;
                for (const auto& player : *getAllPlayersCharacter()) {
                    if (player && 
                        player->getName() == victim &&
                        player->getStatus() != "dead" &&
                        player->getName() != getName()) {
                        playerExists = true;
                        break;
                    }
                }
                
                if (playerExists) {
                    std::cout << "Выбрана жертва: " << victim << "\n";
                    return victim;
                } else {
                    std::cout << "Игрок '" << victim << "' не найден, мертв или это вы сами. Попробуйте снова.\n";
                }
            } else {
                std::cout << "Имя не может быть пустым. Попробуйте снова.\n";
            }
        }
    }
    
    // Выполнение убийства
    std::string performKill(const std::string& victim) {
        // Находим игрока в списке и убиваем его
        for (const auto& player : *getAllPlayersCharacter()) {
            if (player && player->getName() == victim && player->getStatus() != "protected"){
                player->setStatus("wounded");
                std::cout << name + " (маньяк) убил " + victim + "!\n";
                return victim;
            }
        }
        return "";
    }

};
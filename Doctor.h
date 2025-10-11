#pragma once
#include "PlayableCharacter.h"
#include "ActionCoroutine.h"
#include <random>
#include <vector>

class Doctor : public PlayableCharacter {
private:
    std::string lastPatient; // Последний вылеченный пациент

public:
    Doctor(std::string name, 
        SmartPtr<std::vector<std::string>> generalChat, 
        SmartPtr<std::vector<std::string>> doctorChat, 
        bool IsPerson) 
        : PlayableCharacter(name, generalChat, "doctor", IsPerson),
          lastPatient("") 
    {
        // Добавляем чат докторов
        addChat("doctor", doctorChat);
        std::cout << name + " присоединился к чату докторов\n";
    }
    
    // Получение последнего пациента
    std::string getLastPatient() const {
        return lastPatient;
    }
    
    // Корутина для специального действия доктора
    virtual ActionCoroutine performSpecialActionCoroutine() override {
        if (status == "dead" || did_step) {
            co_return;
        }
        
        std::cout << name + " (доктор) начинает выбор пациента для лечения...\n";
        
        // Этап 1: Выбор пациента
        std::string target = choosePatient();
        std::cout << name + " выбрал пациента: " + target + "\n";
        // co_await std::suspend_always{};
        
        // Этап 2: Лечение пациента
        sendMessage("doctor", "Лечу пациента: " + target);
        std::cout << name + " (доктор) лечит " + target + "\n";
        
        // Сохраняем последнего пациента
        lastPatient = target;
        did_step = true;
        // co_await std::suspend_always{};
        
        co_return;
    }
    

private:
    // Функция для выбора пациента с использованием allPlayers
    std::string choosePatient() {
        // Получаем список всех игроков из базового класса
        auto a = getAllPlayersCharacter()->empty();
        if (a) {
            std::cout << name + ": список игроков пуст!\n";
            return "";
        }
        
        // Собираем список возможных пациентов (живые игроки, включая себя)
        std::vector<std::string> potentialPatients;
        
        for (const auto& player : *getAllPlayersCharacter()) {
            if (!player) continue; 
            if (player && 
                (player->getStatus() != "dead") && (player->getName() != lastPatient)) { // Только живые и не предыдущий
                potentialPatients.push_back(player->getName());
            }
        }
        
        if (potentialPatients.empty()) {
            std::cout << name + ": нет подходящих пациентов!\n";
            return "";
        }
        
        std::string patient;
        if (RealPlayer()) {
            std::cout << "Нужно выбрать пациента из: " << std::endl;
            for (auto v : potentialPatients) {
                std::cout << v << std::endl;
            }
            std::cout << "Предыдущий пациент: "<<lastPatient << std::endl;
            patient = realChoosePatient(patient);
        } else {
            // Автоматический выбор для бота
            patient = choosePatientAI(potentialPatients);
        }
        
        return patient;
    }

    // Автоматический выбор пациента для бота
    std::string choosePatientAI(const std::vector<std::string>& potentialPatients) {
        // Стратегия доктора-бота:
        
        std::random_device rd;
        std::mt19937 gen(rd());
        
        std::uniform_int_distribution<> dis(0, potentialPatients.size() - 1);
        std::string patient = potentialPatients[dis(gen)];
        for (const auto& player : *getAllPlayersCharacter()) {
            if (!player) continue; 
            if (player && player->getName() == patient) {
                player->setStatus("protected");
                std::cout << name + " случайно выбрал пациента из " << potentialPatients.size() 
                << " кандидатов: " << patient << "\n";  
                lastPatient =  patient;                
                return patient;
            }
        }
        return "";
    }

    // Интерактивный выбор для реального игрока
    std::string realChoosePatient(std::string &patient) {
        while (true) {
            std::cout << name + " (доктор), введите имя пациента для лечения: ";
            std::getline(std::cin, patient);
        
            // Убираем лишние пробелы
            patient.erase(0, patient.find_first_not_of(" \t"));
            patient.erase(patient.find_last_not_of(" \t") + 1);
        
            if (!patient.empty()) {
                // Проверяем, существует ли такой игрок и жив ли он
                bool playerExists = false;
                for (const auto& player : *getAllPlayersCharacter()) {
                    if (!player) continue; 
                    if (player && 
                        (player->getName() == patient) &&
                        (player->getStatus() != "dead")&& (player->getName() != lastPatient) ) {
                        playerExists = true;
                        break;
                    }
                }
                
                if (playerExists) {
                    for (const auto& player : *getAllPlayersCharacter()) {
                        if (!player) continue; 
                        if (player && player->getName() == patient) {
                            player->setStatus("protected");
                            std::cout << "Выбран пациент: " << patient << "\n";
                            return patient;
                        }
                    } 
                } else if(patient == lastPatient){
                    std::cout << "Игрок '" << patient << "' лечился в прошлый раз. Попробуйте снова.\n";
                }
                else {
                    std::cout << "Игрок '" << patient << "' не найден или мертв. Попробуйте снова.\n";
                }
            } else {
                std::cout << "Имя не может быть пустым. Попробуйте снова.\n";
            }
        }
    }
    
    // Переопределяем сброс для нового раунда
    void resetForNewRound() override {
        PlayableCharacter::resetForNewRound();
        // lastPatient не сбрасываем - доктор помнит кого лечил
        std::cout << name + " (доктор) готов к новому раунду, последний пациент: " << lastPatient << "\n";
    }
};
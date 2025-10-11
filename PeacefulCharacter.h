#pragma once
#include "PlayableCharacter.h"
#include <ranges>

class PeacefulCharacter : public PlayableCharacter {
private:
    std::string lastVote;  // предыдущий голос

public:
    PeacefulCharacter(std::string name, SmartPtr<std::vector<std::string>> generalChat, bool IsPerson = false) 
        : PlayableCharacter(name, generalChat, "civilian", IsPerson), 
          lastVote(""){
    }
    
    virtual ~PeacefulCharacter() = default;

    // Голосование с учетом предыдущего голоса
    virtual std::string vote(const std::string& targetPlayer) override {
        if (status != "alive") {
            Log(name + " не может голосовать, статус: " + status + "\n");
            return ""; 
        }
        
        if (did_step) {
            Log(name + " уже голосовал в этом раунде\n");
            return "";
        }

        // Логика принятия решения с учетом предыдущего голоса
        std::string finalVote = decideVote(targetPlayer);
        
        Log( name + " голосует за " + finalVote +  "\n");
        
        sendToGeneralChat("Голосую за " + finalVote);
        
        // Сохраняем текущий голос как предыдущий для следующего раунда
        lastVote = finalVote;
        did_step = true;
        
        return finalVote;
    }
    
    // Сброс состояния для нового раунда
    virtual void resetForNewRound() override {
        PlayableCharacter::resetForNewRound();
        Log(name + " (мирный) готов к новому раунду, предыдущий голос: " + lastVote + "\n");
    }

    // Получение предыдущего голоса
    std::string getLastVote() const {
        return lastVote;
    }

private:
    // Логика принятия решения о голосовании
    std::string decideVote(const std::string& suggestedVote) {
        auto players = getAllPlayersCharacter();
        if (!players || players->empty()) {
            return suggestedVote; // fallback
        }

        // Анализируем чат для поиска наиболее подозрительного игрока
        std::string mostSuspiciousFromChat = findMostSuspiciousFromChat();
        if (!mostSuspiciousFromChat.empty() && mostSuspiciousFromChat != lastVote) {
            Log(name + " обнаружил в чате подозрительную активность вокруг " + mostSuspiciousFromChat + "\n");
        }

        // Если ранее уже голосовал за кого-то и этот игрок все еще жив - продолжаем голосовать за него
        if (!lastVote.empty()) {
            // Проверяем, жив ли игрок, за которого голосовали ранее
            bool lastVoteTargetAlive = std::ranges::any_of(*getAllPlayersCharacter(), [this](const auto& player) {
                return ((player) && (player->getName() == lastVote) && (player->getStatus() == "alive") && (player->getName() != name));
            });
            
            if (lastVoteTargetAlive) {
                // Если есть веская причина сменить голос (например, новые доказательства из чата)
                if (shouldChangeVote(suggestedVote)) {
                    // Отдаем приоритет самому подозрительному из чата, если он есть
                    if (!mostSuspiciousFromChat.empty()) {
                        return mostSuspiciousFromChat;
                    }
                    return suggestedVote;
                }
                // Иначе продолжаем голосовать за того же
                return lastVote;
            }
        }
        
        // Первый голос или цель предыдущего голоса мертва - голосуем за самого подозрительного из чата или предложенную цель
        if (!mostSuspiciousFromChat.empty()) {
            return mostSuspiciousFromChat;
        }
        return suggestedVote;
    }

    // Решение о смене голоса с анализом чата
    bool shouldChangeVote(const std::string& newVote) {
        if (newVote != lastVote) {
            return hasStrongEvidence(newVote);
        }
        return false;
    }

    // Проверка наличия  доказательств с анализом чата
    bool hasStrongEvidence(const std::string& playerName) {
        // Анализируем чат для поиска наиболее упоминаемого игрока
        std::string mostMentioned = findMostSuspiciousFromChat();
        
        if (!mostMentioned.empty() && mostMentioned != lastVote) {
            Log(name + " анализирует чат: " + mostMentioned + " часто упоминается как подозрительный\n");
            
            // Если найденный в чате игрок отличается от предыдущего голоса и от нового предложения,
            // с высокой вероятностью меняем голос на него
            if (mostMentioned != lastVote) {
                // Вероятность смены голоса повышается, если игрок часто упоминается в чате
                int mentionFrequency = getMentionFrequency(mostMentioned);
                double changeProbability = std::min(0.3 + (mentionFrequency * 0.1), 0.8); // 30-80% вероятность
                
                bool shouldChange = (static_cast<double>(rand()) / RAND_MAX) < changeProbability;
                if (shouldChange) {
                    Log(name + " решает сменить голос на " + mostMentioned + 
                             " из-за частых упоминаний в чате (частота: " + 
                             std::to_string(mentionFrequency) + ")\n");
                }
                return shouldChange;
            }
        }
        
        return false;
    }

    // Поиск самого подозрительного игрока на основе анализа чата
    std::string findMostSuspiciousFromChat() {
        auto generalChat = chatBuffers["general"];
        if (!generalChat || generalChat->empty()) {
            return "";
        }

        std::unordered_map<std::string, int> playerMentions;
        auto players = getAllPlayersCharacter();
        if (!players || players->empty()) { 
            return "";
        }      

        // Собираем статистику упоминаний имен игроков в чате
        for (const auto& message : *generalChat) {
            for (const auto& player : *players | std::views::filter([](const auto& player) -> bool { return player; })) {
                std::string playerName = player->getName();
                // Ищем упоминание имени игрока в сообщении
                if (message.find(playerName) != std::string::npos) {
                    playerMentions[playerName]++;
                }
            }
        }

        // Находим игрока с наибольшим количеством упоминаний
        std::string mostMentioned;
        int maxMentions = 0;
        
        for (const auto& [playerName, count] : playerMentions) {
            // Проверяем, что игрок жив (не голосуем за мертвых)
            bool isAlive = false;
            for (const auto& player : *players | std::views::filter([playerName, this](const auto& player) -> bool { 
                return ((player) && (player->getName() == playerName) && (player->getStatus() == "alive")&& (player->getName() != name)); 
            })) {
                isAlive = true;
            }
            
            if (isAlive && count > maxMentions) {
                maxMentions = count;
                mostMentioned = playerName;
            }
        }

        if (!mostMentioned.empty()) {
            Log(name + " обнаружил, что " + mostMentioned + 
                     " чаще всего упоминается в чате (" + std::to_string(maxMentions) + " раз)\n");
        }

        return mostMentioned;
    }

    // Получение частоты упоминания конкретного игрока в чате
    int getMentionFrequency(const std::string& playerName) {
        auto generalChat = chatBuffers["general"];
        if (!generalChat) return 0;

        int count = std::ranges::count_if(*generalChat, [playerName](const auto& message) {
            return (message.find(playerName) != std::string::npos);
        });
        return count;
    }

    // Специальное действие для мирного игрока
    virtual ActionCoroutine performSpecialActionCoroutine() override {
        
        if (status == "dead" || did_step) {
            co_return;
        }
        
        // Мирный игрок анализирует чат для поиска подозрительных
        std::cout << name + " анализирует чат в поисках подозрительных игроков...\n";
        
        std::string suspiciousPlayer = findMostSuspiciousFromChat();
        if (!suspiciousPlayer.empty()) {
            Log(name + " считает " + suspiciousPlayer + " подозрительным на основе анализа чата\n");
            sendToGeneralChat("Я заметил подозрительное поведение у " + suspiciousPlayer);
        }
        
        // co_await std::suspend_always{};
        
        did_step = true;
        
        co_return;
    }
};
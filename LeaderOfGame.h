#pragma once
#include "Player.h"
#include "PlayableCharacter.h"
#include "Doctor.h"
#include "Sheriff.h"
#include "Maniac.h"
#include "Mafia.h"
#include <vector>
#include <map>
#include <ranges>
#include <concepts>
#include <random>
#include <algorithm>
#include "PeacefulCharacter.h"
#include "SmartPtr.h"
#include "Logger.h"


template<typename T>
concept ValidRoles = requires(T obj) {
    { obj.getAllPlayersCharacter() } -> std::convertible_to<SmartPtr<std::vector<SmartPtr<PlayableCharacter>>>>;
};

template<typename T>
concept ValidId = requires(T obj) {
    { obj.vote("target") } -> std::convertible_to<std::string>;
};

template<typename T>
concept ValidStatus = requires(T obj) {
    { obj.getStatus() } -> std::convertible_to<std::string>;
    { obj.setStatus("alive") };
};

template<typename T>
concept PlayableCharacterConcept =
    ValidRoles<T> &&
    ValidId<T> &&
    ValidStatus<T>;

template<PlayableCharacterConcept T>
SmartPtr<PlayableCharacter> InitializeSpecialPlayer(std::string name, SmartPtr<std::vector<std::string>> generalChat, SmartPtr<std::vector<std::string>> specialChat, bool IsPerson) {
    return SmartPtr<PlayableCharacter>(new T(name, generalChat, specialChat, IsPerson));
}

template<PlayableCharacterConcept T>
SmartPtr<PlayableCharacter> InitializeNotSpecialPlayer(std::string name, SmartPtr<std::vector<std::string>> generalChat) {
    return SmartPtr<PlayableCharacter>(new T(name, generalChat));
}

class LeaderOfGame : public Player {
private:
    bool Person_flag;
    std::map<std::string, int> votes; // Голоса за игроков
    int currentDay;
    SmartPtr<std::vector<SmartPtr<PlayableCharacter>>> allPlayers;

public:
    LeaderOfGame( std::string name,
        SmartPtr<std::vector<std::string>> generalChat, 
        bool Person_flag = false)
        : Player(name, generalChat),
          currentDay(1),
          allPlayers(new std::vector<SmartPtr<PlayableCharacter>>),
          Person_flag(Person_flag)

    {
        // Создаем все чаты в chatBuffers
        chatBuffers["mafia"] = SmartPtr<std::vector<std::string>>(new std::vector<std::string>());
        chatOffsets["mafia"] = 0;
        chatBuffers["doctor"] = SmartPtr<std::vector<std::string>>(new std::vector<std::string>());
        chatOffsets["doctor"] = 0;
        chatBuffers["sheriff"] = SmartPtr<std::vector<std::string>>(new std::vector<std::string>());
        chatOffsets["sheriff"] = 0;
        chatBuffers["maniac"] = SmartPtr<std::vector<std::string>>(new std::vector<std::string>());
        chatOffsets["maniac"] = 0;
        
        std::cout << "Создан лидер игры: " << name << "\n";
    }
    
    SmartPtr<std::vector<SmartPtr<PlayableCharacter>>> getAllPlayers() {
        return allPlayers;
    }

    bool ContinueGame() {
        auto players = getAllPlayers();
        int mafiaCount = 0;
        int maniacCount = 0;
        int goodMensCount = 0;
        for (const auto& player : *players | std::views::filter([this](const auto& player) {
            return ((player) && (player->getStatus() == "alive"));
        })) {
            if (player->getRole() == "mafia") {
                ++mafiaCount;
            } else if (player->getRole() == "maniac") {
                ++maniacCount;
            } else {
                ++goodMensCount;
            }
        }

        if (mafiaCount == 0 && maniacCount == 0) { // good win
            Log("Мирные жители выиграли\n");
            return false;
        } else if (mafiaCount == 0 && maniacCount == 1 && goodMensCount == 1) { // maniac win
            Log("Маньяк выиграл\n");
            return false;
        } else if ((mafiaCount > maniacCount + goodMensCount) || (mafiaCount >= goodMensCount && maniacCount == 0)) { // mafia win
            return false;
            Log("Мафия выиграла\n");
        }else if ( mafiaCount + maniacCount  == 2 && goodMensCount == 0) { //ничья
            return false;
        }
        return true;
    }

    void FinalOfGame() {
        auto players = getAllPlayers();
        int mafiaCount = 0;
        int maniacCount = 0;
        int goodMensCount = 0;
        for (const auto& player : *players | std::views::filter([this](const auto& player) {
            return ((player) && (player->getStatus() == "alive"));
        })) {
            if (player->getRole() == "mafia") {
                ++mafiaCount;
            } else if (player->getRole() == "maniac") {
                ++maniacCount;
            } else {
                ++goodMensCount;
            }
        }

        if (mafiaCount == 0 && maniacCount == 0) { // good win
            Log("Мирные жители выиграли\n");
        } else if (mafiaCount == 0 && maniacCount == 1 && goodMensCount == 1) { // maniac win
            Log("Маньяк выиграл\n");
        } else if ((mafiaCount > maniacCount + goodMensCount) || (mafiaCount >= goodMensCount && maniacCount == 0)) { // mafia win
            Log("Мафия выиграла\n");
        }else if ( mafiaCount + maniacCount  == 2 && goodMensCount == 0) { //ничья
            Log("Ничья\n");
        }
    }
    
    // Получение чатов
    SmartPtr<std::vector<std::string>> getMafiaChat() { return chatBuffers["mafia"]; }
    SmartPtr<std::vector<std::string>> getDoctorChat() { return chatBuffers["doctor"]; }
    SmartPtr<std::vector<std::string>> getSheriffChat() { return chatBuffers["sheriff"]; }
    SmartPtr<std::vector<std::string>> getManiacChat() { return chatBuffers["maniac"]; }
    
    // Создание игры и распределение ролей
    void createGame(const std::vector<std::string>& playerNames, 
                   int mafiaCount = 2, 
                   int doctorCount = 1, 
                   int sheriffCount = 1,
                   int maniacCount = 1) {
        
        std::cout << "\n=== НАЧАЛО СОЗДАНИЯ ИГРЫ ===\n";
        std::cout << "Игроков: " << playerNames.size() << "\n";
        std::cout << "Роли: Мафия(" << mafiaCount << "), Доктор(" << doctorCount 
                  << "), Шериф(" << sheriffCount << "), Маньяк(" << maniacCount 
                  << "), Мирные(" << playerNames.size() - mafiaCount - doctorCount - sheriffCount - maniacCount << ")\n";
        
        // Проверка корректности распределения ролей
        int totalSpecialRoles = mafiaCount + doctorCount + sheriffCount + maniacCount;
        if (totalSpecialRoles > playerNames.size()) {
            std::cout << "Ошибка: слишком много специальных ролей для количества игроков!\n";
            return;
        }
        
        // Создаем копию имен для случайного распределения
        std::vector<std::string> availablePlayers = playerNames;
        std::random_device rd;
        std::mt19937 gen(rd());
        std::shuffle(availablePlayers.begin(), availablePlayers.end(), gen);
        
        int index = 0;
        int randomNumber  = 0;
        if (Person_flag) {
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<> dis(1, 4);
            randomNumber = dis(gen);

        }
        if (randomNumber == 1){
            createMafia(availablePlayers[index], true);
            index++;
            mafiaCount--;
        }else if (randomNumber == 2){
            createDoctor(availablePlayers[index], true);
            index++;
            doctorCount--;
        }else if (randomNumber == 3){
            createSheriff(availablePlayers[index], true);
            index++;
            sheriffCount--;
        }else if (randomNumber == 4){
            createManiac(availablePlayers[index], true);
            index++;
            maniacCount--;
        }

        // Распределяем мафию
        for (int i = 0; i < mafiaCount; i++) {
            if (index < availablePlayers.size()) {
                createMafia(availablePlayers[index]);
                index++;
            }
        }
        
        // Распределяем докторов
        for (int i = 0; i < doctorCount; i++) {
            if (index < availablePlayers.size()) {
                createDoctor(availablePlayers[index]);
                index++;
            }
        }
        
        // Распределяем шерифов
        for (int i = 0; i < sheriffCount; i++) {
            if (index < availablePlayers.size()) {
                createSheriff(availablePlayers[index]);
                index++;
            }
        }
        
        // Распределяем маньяков
        for (int i = 0; i < maniacCount; i++) {
            if (index < availablePlayers.size()) {
                createManiac(availablePlayers[index]);
                index++;
            }
        }
        
        // Остальные - мирные жители
        for (; index < availablePlayers.size(); index++) {
            createCivilian(availablePlayers[index]);
        }
        
        std::cout << "=== ИГРА СОЗДАНА ===\n\n";
        printGameStatus();
    }
    
    // Создание игроков с разными ролями
    void createMafia(const std::string& name, bool IsPerson = false) {
                std::cout << IsPerson << " - мафия\n";

        auto mafia = InitializeSpecialPlayer<Mafia>(name, chatBuffers["general"], chatBuffers["mafia"], IsPerson);
        allPlayers->push_back(mafia);
        mafia->setAllPlayersCharacter(allPlayers);
        std::cout << name << " - мафия\n";
    }
    
    void createDoctor(const std::string& name, bool IsPerson = false) {
                std::cout << IsPerson << " - доктор\n";

        auto doctor = InitializeSpecialPlayer<Doctor>(name, chatBuffers["general"], chatBuffers["doctor"], IsPerson);
        allPlayers->push_back(doctor);
        doctor->setAllPlayersCharacter(allPlayers);
        std::cout << name << " - доктор\n";
    }
    
    void createSheriff(const std::string& name, bool IsPerson  = false) {
        std::cout << IsPerson << " - шериф\n";
        auto sheriff = InitializeSpecialPlayer<Sheriff>(name, chatBuffers["general"], chatBuffers["sheriff"], IsPerson);
        allPlayers->push_back(sheriff);
        sheriff->setAllPlayersCharacter(allPlayers);
        std::cout << name << " - шериф\n";
    }
    
    void createManiac(const std::string& name,  bool IsPerson = false) {
         std::cout << IsPerson << " - маньяк\n";
        auto maniac = InitializeSpecialPlayer<Maniac>(name, chatBuffers["general"], chatBuffers["maniac"], IsPerson);
        allPlayers->push_back(maniac);
        maniac->setAllPlayersCharacter(allPlayers);
        std::cout << name << " - маньяк\n";
    }
    
    void createCivilian(const std::string& name, bool IsPerson = false) {        
        auto civilian = InitializeNotSpecialPlayer<PeacefulCharacter>(name, chatBuffers["general"]);
        allPlayers->push_back(civilian);
        std::cout << name << " - мирный житель\n";
    }
    
    // Добавление голоса
    void addVote(const std::string& voter, const std::string& target) {
        votes[target]++;
        std::cout << voter << " голосует за " << target << "\n";
    }
    
    // Подсчет голосов
    std::string countVotes() {
        std::cout << "\n=== ПОДСЧЕТ ГОЛОСОВ ДЕНЬ " << currentDay << " ===\n";
        
        if (votes.empty()) {
            std::cout << "Голосов нет!\n";
            return "";
        }
        
        // Находим игрока с максимальным количеством голосов
        auto maxVote = std::max_element(votes.begin(), votes.end(),
            [](const std::pair<std::string, int>& a, const std::pair<std::string, int>& b) {
                return a.second < b.second;
            });
        
        // Проверяем ничью
        int maxCount = 0;
        std::vector<std::string> winners;
        for (const auto& vote : votes) {
            if (vote.second > maxCount) {
                maxCount = vote.second;
                winners.clear();
                winners.push_back(vote.first);
            } else if (vote.second == maxCount) {
                winners.push_back(vote.first);
            }
        }
        
        std::string result;
        if (winners.size() > 1) {
            // Ничья - случайный выбор
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<> dis(0, winners.size() - 1);
            result = winners[dis(gen)];
            std::cout << "Ничья! Случайно выбран: " << result << "\n";

        } else {
            result = maxVote->first;
            std::cout << "Результат: " << result << " получает " << maxVote->second << " голосов\n";
        }
        
        // Очищаем голоса для следующего дня
        votes.clear();
        for (auto i: *allPlayers){
            if (!i) continue; 
            i->resetForNewRound();
        }
        ++currentDay;
        
        return result;
    }
    bool killPlayer() {
        std::string victim = countVotes();
        // Находим игрока и меняем статус
        for (auto& player : *allPlayers | std::views::filter([this, victim](const auto& player) {
            return ((player) && (player && player->getName() == victim));
        })) {
            player->setStatus("dead");
            std::cout << "Игрок  " << victim << " выбыл!\n";
            sendMessage("general", "Игрок " + victim + " выбыл!");
            return true;
        }
        
        return false;
    }

    
    // Получение списка живых игроков
    std::vector<std::string> getAlivePlayers() const {
        std::vector<std::string> alive;
        for (auto& player : *allPlayers | std::views::filter([this](const auto& player) {
            return ((player) && ((player->getStatus() == "alive") || (player->getStatus() == "protected")));
        })) {
            player->setStatus("alive");
            alive.push_back(player->getName());
        }
        return alive;
    }
    std::vector<std::string> getDeadPlayers() const {
        std::vector<std::string> dead;
        for (auto& player : *allPlayers | std::views::filter([this](const auto& player) {
            return ((player) && ((player->getStatus() == "dead") || (player->getStatus() == "protected")));
        })) {
            player->setStatus("dead");
            dead.push_back(player->getName());
        }
        return dead;
    }
    
    // Получение списка игроков по роли
    std::vector<std::string> getPlayersByRole(const std::string& role) const {
        std::vector<std::string> players;
        for (const auto& player : *allPlayers | std::views::filter([this, role](const auto& player) {
            return ((player) && (player && player->getRole() == role));
        })) {
            players.push_back(player->getName());
        }
        return players;
    }
    
    // Статус игры
    void printGameStatus() const {
        Log("\n=== СТАТУС ИГРЫ ===\n");
        Log("День: " + std::to_string(currentDay) + "\n");
        
        std::map<std::string, int> roleCount;
        int aliveCount = 0;
        
        for (auto& player : *allPlayers | std::views::filter([this](const auto& player) {
            return ((player) && (player->getStatus() == "alive"));
        })) {
            roleCount[player->getRole()]++;
            aliveCount++;
        }
        
        Log("Живых игроков: " + std::to_string(aliveCount)+"\n");
        for (const auto& role : roleCount) {
            Log(role.first + ": " + std::to_string(role.second)+ "\n");
        }
        Log( "==================\n\n");
    }
    
    // Геттеры
    int getCurrentDay() const { return currentDay; }
    const std::map<std::string, int>& getVotes() const { return votes; }
    
    virtual ~LeaderOfGame()  = default;

std::string countMafiaVotes() {
    std::cout << "\n=== ПОДСЧЕТ ГОЛОСОВ МАФИИ ===\n";
    
    std::map<std::string, int> mafiaVotes;
    
    while (chatBuffers["mafia"]->size() > chatOffsets["mafia"]) {
        std::string message = readMessage("mafia");
        std::string target = extractTargetFromMafiaMessage(message);
        
        if (!target.empty()) {
            mafiaVotes[target]++;
            std::cout << "Голос за: " << target << " (из сообщения: " << message << ")\n";
        }
    }
    
    if (mafiaVotes.empty()) {
        std::cout << "Мафия не выбрала жертву!\n";
        return "";
    }
    
    return findVoteWinner(mafiaVotes, "mafia");
}

std::string extractTargetFromMafiaMessage(const std::string& message) {
    // Ищем двоеточие для разделения имени и сообщения
    size_t colonPos = message.find(':');
    if (colonPos == std::string::npos) return "";
    
    // Берем часть после двоеточия
    std::string content = message.substr(colonPos + 1);
    
    // Убираем пробелы в начале и конце
    content.erase(0, content.find_first_not_of(" \t"));
    content.erase(content.find_last_not_of(" \t") + 1);
    
    // Простой поиск имени игрока в тексте
    for (auto& player : *allPlayers | std::views::filter([this](const auto& player) {
        return ((player) && (player->getStatus() == "alive") && (player->getRole() == "mafia"));
    })) {
        std::string playerName = player->getName();
        if (content.find(playerName) != std::string::npos) {
            return playerName;
        }
    }
    
    return "";
}

std::string findVoteWinner(const std::map<std::string, int>& voteMap, const std::string& voteType = "general") {
    if (voteMap.empty()) return "";
    
    int maxCount = 0;
    std::vector<std::string> winners;
    
    for (const auto& vote : voteMap) {
        if (vote.second > maxCount) {
            maxCount = vote.second;
            winners.clear();
            winners.push_back(vote.first);
        } else if (vote.second == maxCount) {
            winners.push_back(vote.first);
        }
    }
    
    std::string result;
    if (winners.size() > 1) {
        // Ничья - случайный выбор
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, winners.size() - 1);
        result = winners[dis(gen)];
        std::cout << "Ничья! Случайно выбран: " << result << "\n";
        if (voteType == "mafia") {
            sendMessage("mafia", "НИЧЬЯ! Случайно выбрана жертва: " + result);
        }
    } else {
        result = winners[0];
        std::cout << "Результат: " << result << " получает " << maxCount << " голосов\n";
        if (voteType == "mafia") {
            sendMessage("mafia", "Жертва выбрана: " + result);
        }
    }
    
    return result;
}

std::string executeMafiaKill() {
    std::string victim = countMafiaVotes();
    
    if (victim.empty()) {
        std::cout << "Мафия не выбрала жертву\n";
        return "";
    }
    
    // Находим игрока и меняем статус
    for (auto& player : *allPlayers | std::views::filter([this, victim](const auto& player) {
        return ((player) && (player->getName() == victim));
    })) { 
        if (player->getStatus() == "protected") {
            //std::cout << victim << " защищен доктором! Убийство не удалось.\n";
            player->setStatus("alive"); // Снимаем защиту
            return victim;
        } else {
            player->setStatus("dead");
            //std::cout << "Мафия убила " << victim << "!\n";
            //sendMessage("general", "Ночью убили " + victim + "!");
            return victim;
        }
    }
    
    return "";
}

// Простая отправка списка целей мафии
void sendMafiaTargets() {
    auto alivePlayers = getAlivePlayers();
    std::vector<std::string> targets;
    
    // Исключаем мафию из списка целей
    for (const auto& name : alivePlayers) {
        for (auto& player : *allPlayers | std::views::filter([this, name](const auto& player) {
            return ((player) && (player->getName() == name) && (player->getRole() != "mafia"));
        })) {
            targets.push_back(name);
            break;
        }
    }
    
    if (!targets.empty()) {
        std::string targetList = "Доступные цели: ";
        for (const auto& target : targets) {
            targetList += target + " ";
        }
        sendMessage("mafia", targetList);
    }
}
};
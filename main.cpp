#include <iostream>
#include <map>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <future>
#include <coroutine>
#include <random>
#include <chrono>
#include <vector>
#include <thread>
#include "SmartPtr.h"
#include "Logger.h"
#include "Player.h"
#include "PlayableCharacter.h"
#include "Mafia.h"
#include "Doctor.h"
#include "Sheriff.h"
#include "Maniac.h"
#include "LeaderOfGame.h"
#include <iostream>
#include <string>
#include <cstdlib>

int main(int argc, char* argv[]) {
    Logger::getInstance().createLogFile("prepare_to_game");
    // Logger::getInstance().createNewFile("day_" + std::to_string(day_count));
    // Log("что то для лога");

    int playerCount = 0;
    bool Person_flag = false;
    try{
        for (int i = 1; i < argc; i++) {
            std::string arg = argv[i];
            
            if (arg == "-f" ) {
                Person_flag = true;
            }
            else {
                try {
                    playerCount = std::stoi(arg);
                }
                catch (const std::exception& e) {
                    std::cerr << "Ошибка: неверный аргумент '" << arg << "'\n";
                    return 1;
                }
            }
        }

        auto Leader = LeaderOfGame(
            "Leader", 
            SmartPtr<std::vector<std::string>>(new std::vector<std::string>()), 
            Person_flag
        );
        std::vector<std::string> playerNames;
        for(int i = 0; i<playerCount - 1; ++i){
            playerNames.push_back("id"+ std::to_string(i));
        }
        if (Person_flag){
            playerNames.push_back("user");
        }
        else{
            playerNames.push_back("id"+ std::to_string(playerCount - 1));
        }

        Leader.createGame(
            playerNames,
            playerCount / 3
        );

        std::vector<std::thread> threads;
        for (auto& player : *Leader.getAllPlayers()){
            threads.push_back(std::thread([&]() { player->startMessageProcessing(); }));
        }
        threads.push_back(std::thread([&]() { Leader.startMessageProcessing(); }));
        int day_count = 1;
        while (Leader.ContinueGame()) {
            Logger::getInstance().createNewFile("day_" + std::to_string(day_count));
            Leader.printGameStatus();

            std::vector<std::future<void>> futures;
            for (auto& player : *Leader.getAllPlayers()) {
                futures.push_back(std::async(std::launch::async, [&]() {
                    //std::cout << "action " + player->getName() + "\n";
                    if (player->getRole() != "civilian"){
                        auto nightAction = player->performSpecialActionCoroutine();
                        nightAction.handle.resume();
                    }
                }));
            }
            for (auto& future : futures) {
                future.get();
            }
            auto killedByMafia = Leader.executeMafiaKill();
            for (auto i: Leader.getDeadPlayers()){
                Log("Игрок " + i + "был убит" + "\n");
            }
            auto alivePlayersAfterNight = Leader.getAlivePlayers();
            for (auto&  i: *Leader.getAllPlayers() | std::views::filter([](const auto& i) {
                return (i->getStatus() != "dead");
            })) {
                futures.push_back(std::async(std::launch::async, [&]() {
                    //std::cout << "action " + i->getName() + "\n";
                    if (i->getRole() == "civilian"){
                        auto dayAction = i->performSpecialActionCoroutine();
                        dayAction.handle.resume();
                    }
                }));
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<> dis(0, alivePlayersAfterNight.size() - 1);
                auto res = alivePlayersAfterNight[dis(gen)];
                while (res == i->getName()) {
                    res = alivePlayersAfterNight[dis(gen)];
                };
                if (i->getRole() != "civilian") {
                    i->sendToGeneralChat("Думаю мафия "+ res + " \n");
                    Leader.addVote(i->getName(), res);
                }
                else {
                    Leader.addVote(i->getName(), i->vote(res));
                }
            
            }
            Log("=== Этап Голосования ===\n");
            Leader.killPlayer();
            ++day_count;

        }

        std::this_thread::sleep_for(std::chrono::seconds(2));

        
        
        // Ждем завершения всех потоков
        // Даем время на обработку оставшихся сообщений
        std::cout << "\nОжидание обработки сообщений...\n";
        std::this_thread::sleep_for(std::chrono::seconds(2));
        Logger::getInstance().createNewFile("final");
        Leader.FinalOfGame();
        for (const auto& player : *Leader.getAllPlayers()) {
            player->FinalStatistic();
        }


        // Останавливаем игроков
        for (auto& player : *Leader.getAllPlayers()) {
            player->stop();
        }
        Leader.stop();

        for (auto& thread : threads) {
            thread.join();
        }
        return 0;
    }catch (const std::exception& e) {
        std::cerr << "Exception caught: " << e.what() << std::endl;
    }catch (...) {
        std::cerr << "Неизвестная критическая ошибка" << std::endl;
        return 1;
    }
}

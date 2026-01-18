#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <tgbot/tgbot.h>

std::map<int64_t, int64_t> ids;
std::vector<int64_t> que;

void createOneColumnKeyboard(const std::vector<std::string>& buttonStrings, TgBot::ReplyKeyboardMarkup::Ptr& kb)
{
  for (size_t i = 0; i < buttonStrings.size(); ++i) {
    std::vector<TgBot::KeyboardButton::Ptr> row;
    TgBot::KeyboardButton::Ptr button(new TgBot::KeyboardButton);
    button->text = buttonStrings[i];
    row.push_back(button);
    kb->keyboard.push_back(row);
  }
}

void createKeyboard(const std::vector<std::vector<std::string>>& buttonLayout, TgBot::ReplyKeyboardMarkup::Ptr& kb)
{
  for (size_t i = 0; i < buttonLayout.size(); ++i) {
    std::vector<TgBot::KeyboardButton::Ptr> row;
    for (size_t j = 0; j < buttonLayout[i].size(); ++j) {
      TgBot::KeyboardButton::Ptr button(new TgBot::KeyboardButton);
      button->text = buttonLayout[i][j];
      row.push_back(button);
    }
    kb->keyboard.push_back(row);
  }
}

int main() {
    TgBot::Bot bot("8491854633:AAG1D0Z3Ktxe7qyaDmGC2DhTm4VI3yKkUZs");

    TgBot::ReplyKeyboardMarkup::Ptr keyboard(new TgBot::ReplyKeyboardMarkup);
    createKeyboard({
      {"/search", "/stop"}
    }, keyboard);

    bot.getEvents().onCommand("start", [&bot, &keyboard](TgBot::Message::Ptr message) {
        ids[message->chat->id] = ids[message->chat->id] == -1 ? 0 : ids[message->chat->id];
        bot.getApi().sendMessage(message->chat->id, "1", nullptr, nullptr, keyboard);
    });

    // -1 - NOT IN SEARCH
    // 0 - IN SEARCH 
    // ID (INT64_T) - IN DIALOG
    bot.getEvents().onCommand("search", [&bot](TgBot::Message::Ptr message) {
        if (ids.find(message->chat->id) == ids.end()) {
            ids[message->chat->id] = -1;
        }

        if(ids[message->chat->id] == -1) {
            bot.getApi().sendMessage(message->chat->id, "Searching!");
            que.push_back(message->chat->id);
            ids[message->chat->id] = 0;
            if(que.size() >= 2) {
                ids[que.at(0)] = que.at(1);
                ids[que.at(1)] = que.at(0);
                bot.getApi().sendMessage(que.at(0), "I found for you new companion: " + std::to_string(que.at(1)));
                bot.getApi().sendMessage(que.at(1), "I found for you new companion: " + std::to_string(que.at(0)));
                que.clear();
            }
        } else {
            bot.getApi().sendMessage(message->chat->id, "You are in dialog right now.");
        }
    });

    bot.getEvents().onCommand("stop", [&bot](TgBot::Message::Ptr message) {
        auto id1 = ids.find(message->chat->id);
        if(id1 != ids.end() && id1->second != -1){
            try
            {
                bot.getApi().sendMessage(id1->second, "Dialog has been ended.");
                bot.getApi().sendMessage(message->chat->id, "Dialog has been ended.");
                ids[id1->second] = -1;
                ids[message->chat->id] = -1;
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
            }
        }
    });

    bot.getEvents().onAnyMessage([&bot](TgBot::Message::Ptr message) {
        std::clog << typeid(message->chat->id).name() << " " << message->chat->id << " User wrote " << message->text.c_str() << std::endl;

        if (StringTools::startsWith(message->text, "/start") || StringTools::startsWith(message->text, "/search") || StringTools::startsWith(message->text, "/stop")) {
            return;
        }
        if(ids.empty() || ids.size() < 2){
            return;
        }
        if(ids[message->chat->id] == -1 || ids[message->chat->id] == 0){
            bot.getApi().sendMessage(message->chat->id, "You dont have a companion! Type /search to find his");
            return;
        }
        auto id1 = ids.find(message->chat->id);
        bot.getApi().sendMessage(id1->second, "New message from companion: \n" + message->text);
        std::clog << 1 << std::endl;
        bot.getApi().sendMessage(message->chat->id, "Your message has been sended: \n" + message->text);
    });

    // start
    try {
        std::clog << "Bot username: " << bot.getApi().getMe()->username.c_str() << std::endl;
        TgBot::TgLongPoll longPoll(bot);
        while (true) {
            std::clog << "Long poll started" << std::endl;
            longPoll.start();
        }
    } catch (TgBot::TgException& e) {
        std::clog << "error: " << e.what() << std::endl;
    }
    return 0;
}
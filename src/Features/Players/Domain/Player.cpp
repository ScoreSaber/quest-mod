#include "Features/Players/Domain/Player.hpp"

#include <utility>

namespace ScoreSaber::Data
{
    Player::Player(std::string _id) : id(std::move(_id)) {}
    Player::Player() = default;
}

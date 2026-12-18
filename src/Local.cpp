#include "Game.hpp"
namespace tide {
void Game::selectDuelPaint(){
    choice.paint=choice.hull==profile.hull?profile.paint:hulls[choice.hull].paint;
    choice.guestPaint=hulls[choice.guestHull].paint;
    if(choice.guestPaint==choice.paint)choice.guestPaint=5;
}
void Game::versus(bool initial){
    race.reset();showFinish=false;homeRow=6;
    if(initial||!choice.duel()){
        choice={Mode::Duel,profile.course,profile.hull,profile.paint,0,1};
        choice.guestHull=(profile.hull+1)%chassis;
        match.guestCamera=settings().camera;
        selectDuelPaint();
    }
    match.reset();
    transition(Page::Versus);tone(Blip::Click);
}
void Game::newRound(){
    if(!choice.duel()||!race||!race->resultSet)return;
    if(match.complete())match.reset();
    else if(race->winner()>=0){
        ++match.round;
        choice.course=(choice.course+1)%circuits;
    }
    launch();
}
} // namespace tide

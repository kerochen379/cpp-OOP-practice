/*
我的刀盾  Wut Da Dog Doin

1.  有五隻刀盾狗在畫面上，初始有5滴血
    用AD切換控制哪一隻刀盾狗，
    從53行後開始


2.  寫一個DogDoinDog類別繼承TheDog， 加入攻擊，被攻擊，和舉盾功能
    攻擊成功造成1點傷害
    使用JL攻擊左/右邊的刀盾狗，I舉起/放下盾牌
    舉盾時無法被攻擊，也無法攻擊他人
*/



#include <csignal>
#include <iostream>

#ifdef _WIN32
#include <conio.h>
char getch() {
    return _getch();
}
#else
#include <termios.h>
#include <unistd.h>

class TerminalRawMode {
private:
    termios _original{};
    bool _active = false;
public:
    TerminalRawMode() {
        if (tcgetattr(STDIN_FILENO, &_original) == 0) {
            termios raw = _original;

            raw.c_lflag &= ~(ICANON | ECHO);

            tcsetattr(STDIN_FILENO, TCSANOW, &raw);
            _active = true;
        }
    }
    ~TerminalRawMode() {
        if (_active) {
            tcsetattr(STDIN_FILENO, TCSANOW, &_original);
        }
    }
    TerminalRawMode(const TerminalRawMode&) = delete;
    TerminalRawMode& operator=(const TerminalRawMode&) = delete;
};
char getch() {
    TerminalRawMode guard;
    char c;
    if (read(STDIN_FILENO, &c, 1) < 0)
        return '\0';
    return c;
}
#endif

inline void clearScreen(){
    std::cout << "\033[2J\033[H";
    return;
}


class TheDog{
protected:
    TheDog(int initialHealth, TheDog* next = nullptr);

    TheDog *_prev;
    TheDog *_next;
    bool _selected;
    int _health;
    bool modifyHealth(int healthChange);    //return isAlive after modify
public:
    virtual ~TheDog();

    void rightDeleted();
    virtual TheDog* dupeOnLeft() = 0;
    TheDog* getNeighborDog(int direction);
    void setSelectedState(bool state);
    virtual bool attack(int direction, int damage = 1);
    virtual bool attacked(int damage);
    virtual void recursionPrint(char outputCommand) = 0;    // call this to print all the dogs after
    virtual void useSkill() = 0;            // trigger 
};
TheDog::TheDog(int initialHealth, TheDog* next)
    : _selected(false),
    _health(initialHealth),
    _prev(nullptr),
    _next(next)
    {}
TheDog::~TheDog(){
    if (_prev != nullptr)
        _prev->rightDeleted();
    delete _next;
}
void TheDog::rightDeleted(){
    _next = nullptr;
}
TheDog* TheDog::getNeighborDog(int direction){
    if (direction == -1)
        return _prev;
    else if (direction == 1)
        return _next;
    else
        throw std::invalid_argument("should be 1 or -1");
}
bool TheDog::modifyHealth(int healthChange){
    _health += healthChange;
    return (_health > 0);
}
void TheDog::setSelectedState(bool state){
    _selected = state;
}
bool TheDog::attack(int direction, int damage){
    TheDog* target = getNeighborDog(direction);
    if(target == nullptr)
        return true;
    return target->attacked(damage);
}
bool TheDog::attacked(int damage){
    return modifyHealth(-damage);
}


class DogDoinDog : public TheDog{
private:
    bool _shielded;
public:
    DogDoinDog(int initialHealth = 5, DogDoinDog* creator = nullptr);
    TheDog* dupeOnLeft();   // override
    bool attack(int direction); //override
    bool attacked();    // override
    void useSkill();    // override, toggle shield
    void recursionPrint(char outputCommand);  // make all of the dog after print: (s)hield (h)ealth (S)elect (others)->origional charactor
};
DogDoinDog::DogDoinDog(int initialHealth, DogDoinDog* creator) : TheDog(initialHealth, creator){
    _shielded = false;
}
TheDog* DogDoinDog::dupeOnLeft(){
    _prev = new DogDoinDog(_health, this);
    return _prev;
}
bool DogDoinDog::attack(int direction){
    if (_shielded == true)
        return true;
    return TheDog::attack(direction);
}
bool DogDoinDog::attacked(){
    if(_shielded)
        return true;
    return TheDog::attacked(1);
}
void DogDoinDog::useSkill(){
    _shielded = !_shielded;
}
void DogDoinDog::recursionPrint(char outputCommand){
    char output;
    switch(outputCommand) {
    case 's':
        output = _shielded ? '=' : ' ';
        break;
    case 'h':
        output = '0' + _health;
        break;
    case 'S':
        output = _selected ? '^' : ' ';
        break;
    default:
        output = outputCommand;
    }

    std::cout << output << ' ';
    if (_next == nullptr){
        std::cout << std::endl;
        return;
    }
    _next->recursionPrint(outputCommand);
    return;
}


class Screen{
private:
    TheDog *_dogSelected;
    TheDog *_dogHead;
    bool _running;
    char _input;
    void _switchSelected(int direction);
public:
    Screen(int dog_count = 5);
    ~Screen();
    void update();
    void show();
    bool isRunning();
};
Screen::Screen(int dog_count){
    _dogSelected = new DogDoinDog();
    _running = true;
    for(int i = dog_count-1; i >= 1; i--){
        _dogSelected = _dogSelected->dupeOnLeft();
    }
    _dogHead = _dogSelected;
    _dogHead->setSelectedState(true);
    return;
}
Screen::~Screen(){
    delete _dogHead;
}
void Screen::_switchSelected(int direction){
    TheDog* moveTo = _dogSelected->getNeighborDog(direction);
    if (moveTo == nullptr)
        return;
    _dogSelected->setSelectedState(false);
    _dogSelected = moveTo;
    _dogSelected->setSelectedState(true);
}
void Screen::update(){
    _input = getch();
    switch (_input) {
    case 'a':
        _switchSelected(-1);
        break;
    case 'd':
        _switchSelected(1);
        break;
    case 'j':
        if (!_dogSelected->attack(-1))
            _running = false;
        break;
    case 'l':
        if (!_dogSelected->attack(1))
            _running = false;
        break;
    case 'i':
        _dogSelected->useSkill();
        break;
    }
    return;
}
void Screen::show(){
    clearScreen();
    std::cout << "shield:  ";
    _dogHead->recursionPrint('s');
    std::cout << "health:  ";
    _dogHead->recursionPrint('h');
    std::cout << "         ";
    _dogHead->recursionPrint('|');
    std::cout << "select:  ";
    _dogHead->recursionPrint('S');
    return;
}
bool Screen::isRunning(){
    return _running;
}


int main() {
    Screen screen(5);
    screen.show();
    // return 0;
    while (true) {
        screen.update();
        screen.show();
        if(!screen.isRunning())
            break;
    }
    return 0;
}

#pragma once

#include <random>
#include <string>

class TestReactionClavier {
public:
    TestReactionClavier();

    int lancer();
    static std::string appreciation(int tempsMs);

private:
    std::mt19937 generateur;
};

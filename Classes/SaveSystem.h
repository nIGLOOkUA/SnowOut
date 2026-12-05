#ifndef SAVE_SYSTEM_H
#define SAVE_SYSTEM_H

struct SaveData
{
    bool exists = false;
    int checkpoint = 1;
    bool hasAxe = false;
    bool hasCrampons = false;
};

class SaveSystem
{
public:
    static bool hasSave();
    static SaveData load();
    static bool save(const SaveData& data);
    static void clear();
};

#endif
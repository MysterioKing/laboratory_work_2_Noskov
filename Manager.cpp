#include "Manager.h"

#include "Logger.h"
#include "Utils.h"

#include <cmath>
#include <fstream>
#include <iostream>

namespace {
bool containsId(const std::vector<int>& ids, int id) {
    for (int value : ids)
        if (value == id) return true;
    return false;
}
}

void Manager::printMenu() const {
    std::cout << "\n1. Add pipe\n"
              << "2. Add station\n"
              << "3. View all objects\n"
              << "4. Find and manage pipes\n"
              << "5. Find and manage stations\n"
              << "6. Save\n"
              << "7. Load\n"
              << "0. Exit\n";
}

void Manager::addPipe() {
    std::string name = readLine("Pipe name: ");
    double length = readValue<double>("Length (km): ", 0.01, 1000000.0);
    int diameter = readValue<int>("Diameter (mm): ", 1, 1000000);
    bool repairing = readValue<int>("Under repair? (0-no, 1-yes): ", 0, 1);

    pipes.emplace(nextPipeId,
                  Pipe(nextPipeId, name, length, diameter, repairing));
    std::cout << "Pipe added. ID: " << nextPipeId << '\n';
    Logger::getInstance().write("Added pipe ID " + std::to_string(nextPipeId));
    nextPipeId++;
}

void Manager::addStation() {
    std::string name = readLine("Station name: ");
    int workshops = readValue<int>("Number of workshops: ", 1, 10000);
    int working = readValue<int>("Working workshops: ", 0, workshops);
    int stationClass = readValue<int>("Station class: ", 0, 10000);

    stations.emplace(nextStationId,
                     CompressorStation(nextStationId, name, workshops,
                                       working, stationClass));
    std::cout << "Station added. ID: " << nextStationId << '\n';
    Logger::getInstance().write("Added station ID " + std::to_string(nextStationId));
    nextStationId++;
}

void Manager::showAll() const {
    if (pipes.empty()) std::cout << "\nNo pipes.\n";
    for (const auto& item : pipes) item.second.print();

    if (stations.empty()) std::cout << "\nNo stations.\n";
    for (const auto& item : stations) item.second.print();

    Logger::getInstance().write("Viewed all objects");
}

std::vector<int> Manager::findPipes() const {
    std::vector<int> foundIds;
    int filter = readValue<int>(
        "1. Search by name\n2. Search by repair status\nChoice: ", 1, 2);

    if (filter == 1) {
        std::string text = readLine("Part of name: ");
        for (const auto& item : pipes)
            if (item.second.getName().find(text) != std::string::npos)
                foundIds.push_back(item.first);
        Logger::getInstance().write("Searched pipes by name: " + text);
    } else {
        bool repairing = readValue<int>(
            "Under repair? (0-no, 1-yes): ", 0, 1);
        for (const auto& item : pipes)
            if (item.second.isRepairing() == repairing)
                foundIds.push_back(item.first);
        Logger::getInstance().write("Searched pipes by repair status");
    }

    return foundIds;
}

std::vector<int> Manager::findStations() const {
    std::vector<int> foundIds;
    int filter = readValue<int>(
        "1. Search by name\n2. Search by inactive workshop percent\nChoice: ",
        1, 2);

    if (filter == 1) {
        std::string text = readLine("Part of name: ");
        for (const auto& item : stations)
            if (item.second.getName().find(text) != std::string::npos)
                foundIds.push_back(item.first);
        Logger::getInstance().write("Searched stations by name: " + text);
    } else {
        double percent = readValue<double>(
            "Inactive workshops percent: ", 0.0, 100.0);
        for (const auto& item : stations)
            if (std::fabs(item.second.getInactivePercent() - percent) < 0.01)
                foundIds.push_back(item.first);
        Logger::getInstance().write("Searched stations by inactive percent");
    }

    return foundIds;
}

std::vector<int> Manager::selectObjects(
    const std::vector<int>& foundIds, const std::string& objectName) const {
    int mode = readValue<int>(
        "1. Select all found\n2. Select by ID\nChoice: ", 1, 2);

    if (mode == 1) return foundIds;

    std::vector<int> selectedIds;
    int count = readValue<int>(
        "Number of objects: ", 1, static_cast<int>(foundIds.size()));

    while (static_cast<int>(selectedIds.size()) < count) {
        int id = readValue<int>(objectName + " ID: ", 1, 1000000000);

        if (!containsId(foundIds, id))
            std::cout << "This ID is not in the search result.\n";
        else if (containsId(selectedIds, id))
            std::cout << "This ID is already selected.\n";
        else
            selectedIds.push_back(id);
    }

    return selectedIds;
}

void Manager::processFoundPipes(const std::vector<int>& foundIds) {
    int action = readValue<int>(
        "1. Edit\n2. Delete\n0. Return to menu\nChoice: ", 0, 2);
    if (action == 0) return;

    std::vector<int> selectedIds = selectObjects(foundIds, "Pipe");

    if (action == 1) {
        bool repairing = readValue<int>(
            "New repair status (0-no, 1-yes): ", 0, 1);
        for (int id : selectedIds) pipes.at(id).setRepairing(repairing);
        std::cout << "Selected pipes changed.\n";
        Logger::getInstance().write(
            "Batch edited " + std::to_string(selectedIds.size()) + " pipes");
    } else {
        for (int id : selectedIds) pipes.erase(id);
        std::cout << "Selected pipes deleted.\n";
        Logger::getInstance().write(
            "Batch deleted " + std::to_string(selectedIds.size()) + " pipes");
    }
}

void Manager::processFoundStations(const std::vector<int>& foundIds) {
    int action = readValue<int>(
        "1. Edit\n2. Delete\n0. Return to menu\nChoice: ", 0, 2);
    if (action == 0) return;

    std::vector<int> selectedIds = selectObjects(foundIds, "Station");

    if (action == 1) {
        int workshopAction = readValue<int>(
            "1. Start workshop\n2. Stop workshop\nChoice: ", 1, 2);
        int changed = 0;

        for (int id : selectedIds) {
            bool success = workshopAction == 1
                ? stations.at(id).startWorkshop()
                : stations.at(id).stopWorkshop();
            if (success) changed++;
        }

        std::cout << "Changed stations: " << changed << '\n';
        Logger::getInstance().write(
            "Batch edited " + std::to_string(changed) + " stations");
    } else {
        for (int id : selectedIds) stations.erase(id);
        std::cout << "Selected stations deleted.\n";
        Logger::getInstance().write(
            "Batch deleted " + std::to_string(selectedIds.size()) + " stations");
    }
}

void Manager::workWithPipes() {
    if (pipes.empty()) {
        std::cout << "No pipes.\n";
        Logger::getInstance().write("Pipe search: no objects");
        return;
    }

    std::vector<int> foundIds = findPipes();

    if (foundIds.empty()) {
        std::cout << "No pipes found.\n";
        return;
    }

    std::cout << "\nFound pipes: " << foundIds.size() << '\n';
    for (int id : foundIds) pipes.at(id).print();
    processFoundPipes(foundIds);
}

void Manager::workWithStations() {
    if (stations.empty()) {
        std::cout << "No stations.\n";
        Logger::getInstance().write("Station search: no objects");
        return;
    }

    std::vector<int> foundIds = findStations();

    if (foundIds.empty()) {
        std::cout << "No stations found.\n";
        return;
    }

    std::cout << "\nFound stations: " << foundIds.size() << '\n';
    for (int id : foundIds) stations.at(id).print();
    processFoundStations(foundIds);
}

void Manager::save() const {
    std::string fileName = readLine("File name: ");
    std::ofstream file(fileName);

    if (!file) {
        std::cout << "Cannot open file.\n";
        Logger::getInstance().write("Could not save to " + fileName);
        return;
    }

    file << pipes.size() << '\n';
    for (const auto& item : pipes) file << item.second;

    file << stations.size() << '\n';
    for (const auto& item : stations) file << item.second;

    std::cout << "Data saved.\n";
    Logger::getInstance().write("Saved data to " + fileName);
}

void Manager::load() {
    std::string fileName = readLine("File name: ");
    std::ifstream file(fileName);

    if (!file) {
        std::cout << "File not found.\n";
        Logger::getInstance().write("Could not load " + fileName);
        return;
    }

    std::unordered_map<int, Pipe> loadedPipes;
    std::unordered_map<int, CompressorStation> loadedStations;
    int pipeCount, stationCount;

    if (!(file >> pipeCount) || pipeCount < 0) {
        std::cout << "Invalid file.\n";
        Logger::getInstance().write("Invalid file " + fileName);
        return;
    }
    file.ignore(10000, '\n');

    for (int i = 0; i < pipeCount; i++) {
        Pipe pipe;
        if (!(file >> pipe) || !loadedPipes.emplace(pipe.getId(), pipe).second) {
            std::cout << "Invalid pipe data.\n";
            Logger::getInstance().write("Invalid pipe data in " + fileName);
            return;
        }
    }

    if (!(file >> stationCount) || stationCount < 0) {
        std::cout << "Invalid station data.\n";
        Logger::getInstance().write("Invalid station data in " + fileName);
        return;
    }
    file.ignore(10000, '\n');

    for (int i = 0; i < stationCount; i++) {
        CompressorStation station;
        if (!(file >> station) ||
            !loadedStations.emplace(station.getId(), station).second) {
            std::cout << "Invalid station data.\n";
            Logger::getInstance().write("Invalid station data in " + fileName);
            return;
        }
    }

    pipes = loadedPipes;
    stations = loadedStations;
    nextPipeId = 1;
    nextStationId = 1;

    for (const auto& item : pipes)
        if (item.first >= nextPipeId) nextPipeId = item.first + 1;
    for (const auto& item : stations)
        if (item.first >= nextStationId) nextStationId = item.first + 1;

    std::cout << "Data loaded.\n";
    Logger::getInstance().write("Loaded data from " + fileName);
}

void Manager::run() {
    Logger::getInstance().write("Program started");

    while (true) {
        printMenu();
        int command = readValue<int>("Choice: ", 0, 7);
        Logger::getInstance().write(
            "Selected menu item " + std::to_string(command));

        switch (command) {
        case 0:
            Logger::getInstance().write("Program finished");
            return;
        case 1: addPipe(); break;
        case 2: addStation(); break;
        case 3: showAll(); break;
        case 4: workWithPipes(); break;
        case 5: workWithStations(); break;
        case 6: save(); break;
        case 7: load(); break;
        }
    }
}

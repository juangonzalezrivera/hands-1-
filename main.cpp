#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <map>

using namespace std;

// 1. Estructura de Registros
struct Registers {
    int PC = 0;          // Program Counter
    string IR = "";      // Instruction Register
    int ACC = 0;         // Accumulator
    int MAR = 0;         // Memory Address Register
    string MBR = "";     // Memory Buffer Register

    // Registros de Propósito General
    int AL = 0, AH = 0, BL = 0, BH = 0;
};

// 2. Clase Instrucción (Representación post-decodificación)
class Instruction {
public:
    string name;
    vector<string> args;
    int length;

    Instruction() : length(0) {}

    // Interpretación de longitud
    void setFromTokens(const vector<string>& tokens) {
        if (tokens.empty()) return;
        name = tokens[0];
        for (size_t i = 1; i < tokens.size(); ++i) {
            args.push_back(tokens[i]);
        }
        length = args.size(); // 0, 1, o 2 argumentos
    }
};

// 3. Analizador Léxico (Decodificador de Tokens)
class Lexer {
public:
    static vector<string> tokenize(const string& source) {
        vector<string> tokens;
        string token;
        // Reemplazamos delimitadores comunes por espacios para el split
        string cleanSource = source;
        for (char& c : cleanSource) {
            if (c == ',' || c == ';') c = ' ';
        }

        stringstream ss(cleanSource);
        while (ss >> token) {
            tokens.push_back(token);
        }
        return tokens;
    }
};

// 4. Clase CPU
class CPU {
private:
    Registers regs;
    vector<string>& memory; // Referencia a la memoria principal de la VM
    bool isRunning;

    // Métodos auxiliares
    int* getRegisterPointer(const string& regName) {
        if (regName == "AL") return &regs.AL;
        if (regName == "AH") return &regs.AH;
        if (regName == "BL") return &regs.BL;
        if (regName == "BH") return &regs.BH;
        return nullptr;
    }

    void printState(const string& cycleState) {
        cout << "\n--- ESTADO: " << cycleState << " ---" << endl;
        cout << "PC: " << setw(3) << regs.PC << " | MAR: " << setw(3) << regs.MAR
             << " | MBR: " << setw(12) << left << regs.MBR << right << " | IR: " << regs.IR << endl;
        cout << "ACC: " << setw(2) << regs.ACC << " | AL: " << setw(2) << regs.AL
             << " | AH: " << setw(2) << regs.AH << " | BL: " << setw(2) << regs.BL
             << " | BH: " << setw(2) << regs.BH << endl;
    }

public:
    CPU(vector<string>& mainMemory) : memory(mainMemory), isRunning(false) {}

    void start() {
        isRunning = true;
        regs.PC = 0;

        while (isRunning) {
            Instruction currentInstr;

            // --- 1. FETCH ---
            regs.MAR = regs.PC;
            regs.MBR = memory[regs.MAR];
            regs.IR = regs.MBR;
            regs.PC++;
            printState("FETCH");

            // --- 2. DECODE ---
            vector<string> tokens = Lexer::tokenize(regs.IR);
            currentInstr.setFromTokens(tokens);
            printState("DECODE");

            // --- 3. EXECUTE ---
            executeInstruction(currentInstr);
            printState("EXECUTE");

            if (!isRunning) break;
        }
    }

    void executeInstruction(const Instruction& inst) {
        string op = inst.name;
        // Convertimos a mayúsculas para evitar problemas
        for (auto & c: op) c = toupper(c);

        if (op == "START") {
            // Inicialización general si es necesario
        }
        else if (op == "STOP") {
            isRunning = false;
        }
        else if (op == "MOVE") {
            // move reg addr (Directo) o move reg val (Inmediato)
            if (inst.length == 2) {
                int* destReg = getRegisterPointer(inst.args[0]);
                if (destReg) {
                    try {
                        // Por simplicidad, asumimos direccionamiento inmediato (valor directo)
                        // Para direccionamiento directo a memoria, leeríamos memory[stoi(inst.args[1])]
                        *destReg = stoi(inst.args[1]);
                    } catch (...) {
                        cout << "Error: Argumento inválido en MOVE." << endl;
                    }
                }
            }
        }
        else if (op == "ADD") {
            // add reg1 reg2
            if (inst.length == 2) {
                int* reg1 = getRegisterPointer(inst.args[0]);
                int* reg2 = getRegisterPointer(inst.args[1]);
                if (reg1 && reg2) {
                    regs.ACC = *reg1 + *reg2; // El resultado va al Acumulador
                    *reg1 = regs.ACC;         // Y convencionalmente se actualiza el reg origen
                }
            }
        }
        else if (op == "STO") {
            // sto addr (Guarda el valor del ACC en la dirección de memoria)
            if (inst.length == 1) {
                int addr = stoi(inst.args[0]);
                if (addr < memory.size()) {
                    memory[addr] = to_string(regs.ACC);
                    cout << ">> Memoria[" << addr << "] actualizada a: " << regs.ACC << endl;
                }
            }
        }
    }
};

// 5. Máquina Virtual (Integra Memoria, Cargador y CPU)
class VirtualMachine {
private:
    vector<string> mainMemory;
    CPU cpu;

public:
    VirtualMachine() : mainMemory(256, ""), cpu(mainMemory) {}

    // El Cargador de Programa
    void loadProgram(const vector<string>& program) {
        for (size_t i = 0; i < program.size(); ++i) {
            mainMemory[i] = program[i];
        }
        cout << "Programa cargado en memoria (" << program.size() << " instrucciones)." << endl;
    }

    void run() {
        cpu.start();
    }
};

int main() {
    VirtualMachine vm;

    // Programa a analizar y ejecutar
    // 1. Inicia
    // 2. Mueve valor inmediato 15 a AL
    // 3. Mueve valor inmediato 10 a BL
    // 4. Suma AL y BL (Resultado en ACC y en AL)
    // 5. Guarda el Acumulador en la dirección de memoria 50
    // 6. Fin
    vector<string> program = {
        "start",
        "move AL, 15",
        "move BL, 10",
        "add AL, BL",
        "sto 50",
        "stop"
    };

    vm.loadProgram(program);

    cout << "\nIniciando Ciclo Máquina...\n";
    vm.run();

    return 0;
}

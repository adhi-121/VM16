#include<bits/stdc++.h>
using namespace std;

struct CPU{
    uint16_t mem[256]={0};
    uint16_t regs[4]={0};
    uint16_t pc=0;
    uint16_t ir=0;
    bool r_flag=true;
    void fetch(){
        if(pc>=256){
            r_flag=false;
            return;
        }
        ir=mem[pc++];
    }
    uint8_t opcode=0,dr=0,sr=0,imm=0;
    void decode(){
        opcode=(ir>>12)&0xF;
        dr=(ir>>10)&0x3;
        sr=(ir>>8)&0x3;
        imm=ir&0xFF;
    }
    void execute(){
        switch(opcode){
            case 0x0:
                break;
            case 0x1:
                regs[dr]=imm;
                break;
            case 0x2:
                regs[dr]=regs[sr];
                break;
            case 0x3:
                regs[dr]=regs[sr]+regs[dr];
                break;
            case 0x4:
                regs[dr]=regs[dr]-regs[sr];
                break;
            case 0x5:
                regs[dr]=mem[imm];
                break;
            case 0x6:
                mem[imm]=regs[sr];
                break;
            case 0x7:
                pc=imm;
                break;
            case 0x8:
                if(regs[dr]!=0) pc=imm;
                break;
            case 0x9:
                cout<<regs[dr]<<'\n';
                break;
            case 0xF:
                r_flag=false;
                break;
            default:
                throw runtime_error("Invalid opcode: "+to_string(opcode));
        }
    }
}cpu;

unordered_map<string,uint8_t>opcodes={
    {"NOP",0x0},
    {"LDI",0x1},
    {"MOV",0x2},
    {"ADD",0x3},
    {"SUB",0x4},
    {"LOAD",0x5},
    {"STORE",0x6},
    {"JMP",0x7},
    {"JNZ",0x8},
    {"PRINT",0x9},
    {"HALT",0xF}
};

uint8_t parseRegister(string reg){
    if(reg.size()!=2||reg[0]!='R'||reg[1]-'0'>3 || reg[1]-'0'<0)
        throw runtime_error("Invalid register");
    return reg[1]-'0';
}

uint8_t parseNumber(string num){
    try{
        size_t pos;
        unsigned long value=stoul(num, &pos);
        if(pos!=num.size()||value>255)
            throw runtime_error("Invalid number");
        return static_cast<uint8_t>(value);
    }
    catch(const invalid_argument&){
        throw runtime_error("Invalid number");
    }
    catch(const out_of_range&){
        throw runtime_error("Number out of range");
    }
}

uint8_t parseAddress(string addr){
    if(addr.size()<3||addr.front()!='['||addr.back()!=']')
        throw runtime_error("Invalid memory address");
    string num=addr.substr(1,addr.size()-2);
    return parseNumber(num);
}

uint16_t assembleInstruction(string line){
    for(char &c:line)
        if(c==',')
            c=' ';

    stringstream ss(line);
    string token;
    vector<string>tokens;

    while(ss>>token)
        tokens.push_back(token);
    if(tokens.empty())
        throw runtime_error("Empty instruction");

    auto it=opcodes.find(tokens[0]);
    if(it==opcodes.end())
        throw runtime_error("Invalid instruction: "+tokens[0]);

    uint8_t opcode=it->second;
    uint8_t dr=0,sr=0,imm=0;

    int x=1;
    switch(opcode){
        case 0x0: 
        case 0xF: 
            if(tokens.size()!=1)
                throw runtime_error("Unexpected operands");
            break;
        case 0x1: 
            if(tokens.size()!=3)
                throw runtime_error("Expected: LDI Rx, value");
            dr=parseRegister(tokens[x++]);
            imm=parseNumber(tokens[x++]);
            break;
        case 0x2: 
        case 0x3: 
        case 0x4: 
            if(tokens.size()!=3)
                throw runtime_error("Expected two registers");
            dr=parseRegister(tokens[x++]);
            sr=parseRegister(tokens[x++]);
            break;
        case 0x5: 
            if(tokens.size()!=3)
                throw runtime_error("Expected: LOAD Rx, [address]");
            dr=parseRegister(tokens[x++]);
            imm=parseAddress(tokens[x++]);
            break;
        case 0x6: 
            if(tokens.size()!=3)
                throw runtime_error("Expected: STORE [address], Rx");
            imm=parseAddress(tokens[x++]);
            sr=parseRegister(tokens[x++]);
            break;
        case 0x7: 
            if(tokens.size()!=2)
                throw runtime_error("Expected: JMP address");
            imm=parseNumber(tokens[x++]);
            break;
        case 0x8: 
            if(tokens.size()!=3)
                throw runtime_error("Expected: JNZ Rx, address");
            dr=parseRegister(tokens[x++]);
            imm=parseNumber(tokens[x++]);
            break;
        case 0x9: 
            if(tokens.size()!=2)
                throw runtime_error("Expected: PRINT Rx");
            dr=parseRegister(tokens[x++]);
            break;
    }
    return (opcode << 12)|(dr << 10)|(sr << 8)|imm;
}

void readFile(){
    ifstream file("program.asm");
    if(!file.is_open())
        throw runtime_error("File not found");
    string line;
    vector<uint16_t> program;
    int lineNumber = 0;

    while(getline(file,line)){
        lineNumber++;
        if(line.find_first_not_of(" \t\r\n")==string::npos)
            continue;
        if(program.size() >= 256)
            throw runtime_error("Program exceeds memory capacity");
        try{
            program.push_back(assembleInstruction(line));
        }
        catch(const exception &e){
            throw runtime_error("Line "+to_string(lineNumber)+": " +e.what());
        }
    }
    for(size_t i=0;i<program.size();i++)
        cpu.mem[i]=program[i];
}

int main(){
    try{
        readFile();
        while(cpu.r_flag){
            cpu.fetch();
            if(!cpu.r_flag)
                break;
            cpu.decode();
            cpu.execute();
        }
    }
    catch(const exception &e){
        cerr<<"Error: "<<e.what()<<"\n";
        return 1;
    }
    return 0;
}
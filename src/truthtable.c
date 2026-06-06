#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    AND,         //0
    OR,          //1
    NAND,        //2
    NOR,         //3
    XOR,         //4
    NOT,         //5
    PASS,        //6
    DECODER,     //7
    MULTIPLEXER  //8
} Operator;

typedef struct gate {
    Operator op;
    int size;
    int count;
    int *params;
} Gate;

typedef struct parameter{
    char symbol[17];
    int index;
} Parameter;

//represent circuit using a linked list
typedef struct gateNode {
    Gate gate;
    struct gateNode *next;
} GateNode;

//globals needed to compute circuit, size of 1024 is arbitrary
GateNode *gfront = NULL;
GateNode *glast = NULL;

int totalparams = 0;
int totalinputs = 0;
int totaloutputs = 0;

Parameter parameters[1024];
int inputindex[1024];
int outputindex[1024];

//
// functions
//

int findParamIndex(char *symbol){

    //need a case for inputs being direct constant (values[1000]=1, values[1001]=0)
    if (strcmp(symbol, "1") == 0) return 1000;
    if (strcmp(symbol, "0") == 0) return 1001;

    //search our array of parameters for the variable name, if there alr, return its value
    for (int i = 0; i < totalparams; i++){
        if (strcmp(parameters[i].symbol, symbol) == 0){
            return parameters[i].index;
        }
    }

    //else, its not there, add it in and update its index
    strcpy(parameters[totalparams].symbol, symbol);
    parameters[totalparams].index = totalparams;

    //increment total b/c we added one, but return the index below since thats where we added into  
    totalparams++;
    return totalparams-1;

}

Operator gateType(char *name){

    //compare the operand string with our enum and return that enum
    if (strcmp(name, "AND") == 0) return AND;
    else if (strcmp(name, "OR") == 0) return OR;
    else if (strcmp(name, "NAND") == 0) return NAND;
    else if (strcmp(name, "NOR") == 0) return NOR;
    else if (strcmp(name, "XOR") == 0) return XOR;
    else if (strcmp(name, "NOT") == 0) return NOT;
    else if (strcmp(name, "PASS") == 0) return PASS;
    else if (strcmp(name, "DECODER") == 0) return DECODER;
    else if (strcmp(name, "MULTIPLEXER") == 0) return MULTIPLEXER;

    //if this returns, operator name was invalid (check test file for typo)
    return -1;  
}

void insertGate(Gate gate){

    //create a gate node
    GateNode *newNode = (GateNode *)malloc(sizeof(GateNode));
    newNode->gate = gate;
    newNode->next = NULL;

    //front is null, insert there
    if(gfront == NULL){
        gfront= newNode;
        glast = newNode;

    //make last node->next = new node, since adding to end of LL
    } else {
        glast->next = newNode;
        glast = newNode;
    }
    return;
}

void freeList(){
    GateNode *ptr = gfront;
    while (ptr!=NULL){
        free(ptr->gate.params);
        GateNode *temp = ptr;
        ptr = ptr->next;
        free(temp);
    }
}

void computeGate(Gate *gate, int *values){

    //grab the input gate's array of parameters
    int *gp = gate->params;

    switch (gate->op){

        //see lecture notes for how these gates work
	
	//gates with 3 params, gp[2] is out and gp[0] & gp[1] are inputs
        case AND:{
            values[gp[2]] = values[gp[0]] & values[gp[1]];
            break;
        }
        case OR:{
            values[gp[2]] = values[gp[0]] | values[gp[1]];
            break; 
        }
        case NAND:{
            values[gp[2]] = !(values[gp[0]] & values[gp[1]]);
            break;
        }
        case NOR:{
            values[gp[2]] = !(values[gp[0]] | values[gp[1]]);
            break;
        }
        case XOR:{
            values[gp[2]] = (values[gp[0]] ^ values[gp[1]]);
            break;
        }

	//2 params, gp[1] is out and gp[0] is input 
        case NOT:{
            values[gp[1]] = !values[gp[0]];
            break;
        }
        case PASS:{
            values[gp[1]] = values[gp[0]];
            break;
        }


        case DECODER: {
            int index = 0;
            int s = gate->size;
            for (int i = 0; i < s; i++){
                index = (index << 1) | values[gp[i]];
            }
            for (int i = 0; i < (1<<gate->size); i++){
                if (gp[s + i] != -1){
                    if (i==index){
                        values[gp[s+i]] = 1;
                    } else {
                        values[gp[s+i]] = 0;
                    }
                }
            }
	    break;
        }

        case MULTIPLEXER: {
            int index = 0;
            int s = gate->size;

            for (int i = 0; i < s; i++){
                index = (index << 1) | values[gp[(1<<s) + i]];
            }
            values[gp[(1<<s) + s]] = values[gp[index]];
            break;
        }

    }
}

void computeCircuit(){

    int totalrows = 1 << totalinputs;
    int values[1024] = {0};

    //in case inputs are a constant 0 or 1 as their name, must treat that as a name 
    values[1000] = 1;
    values[1001] = 0;

    for (int rows = 0; rows < totalrows; rows++){

        for (int i = 0; i < totalinputs; i++){
            int x = (rows >> (totalinputs - i - 1)) & 1;
            values[inputindex[i]] = x;
            printf("%d ", x);
        }

        GateNode *ptr = gfront;
        while (ptr!=NULL){
            computeGate(&ptr->gate, values);
            ptr = ptr->next;
        }

        printf("|");
        for (int i = 0; i < totaloutputs; i++){
            printf(" %d", values[outputindex[i]]);
        }
        printf("\n");

    }
    return;
}

//
// main 
//

int main(int argc, char **argv){

    //expecting 2 input, program name and file
    if (argc!=2) exit(1);
    int f;

    //read the file
    FILE *file = fopen(argv[1], "r");
    if (file==NULL) exit(1);

    char buffer[17];

    //read in inputs 
    f = fscanf(file, " %16s", buffer); //expecting "INPUT"
    if (f!=1) exit(1);

    int count = 0;
    f = fscanf(file, "%d", &count);
    if (f!=1) exit(1);
    for (int i = 0; i<count; i++){
        f = fscanf(file, " %16s", buffer); 
        if (f!=1) exit(1);
        inputindex[totalinputs] = findParamIndex(buffer);
        totalinputs++;
    }

    //read in outputs
    f = fscanf(file, " %16s", buffer); //expecting "OUTPUT"
    if (f!=1) exit(1);

    f = fscanf(file, "%d", &count);
    if (f!=1) exit(1);
    for (int i = 0; i<count; i++){
        f = fscanf(file, " %16s", buffer); 
        if (f!=1) exit(1);
        outputindex[totaloutputs] = findParamIndex(buffer);
        totaloutputs++;
    }

    //read in gates
    while (fscanf(file, " %16s", buffer) == 1){

        Gate gate;
        gate.op = gateType(buffer);
        gate.params = malloc(1000 * sizeof(int)); //arbitrary set aside amt
        gate.size = 0;
        gate.count = 0;

        //all are of size 3, 2 inputs and 1 output
        if (gate.op == AND || gate.op == OR || gate.op == NAND || gate.op == NOR || gate.op == XOR){

            for (int i = 0; i<3; i++){
                f= fscanf(file, " %16s", buffer);
                if (f!=1) exit(1);

                if(strcmp(buffer, "_") == 0){
                    gate.params[gate.count] = -1;
                    gate.count++;
                } else {
                    int index = findParamIndex(buffer);
                    gate.params[gate.count] = index;
                    gate.count++;
                }
            }
        }

        //size 2, one input one output
        if (gate.op == NOT || gate.op == PASS){

            for (int i = 0; i<2; i++){
                f= fscanf(file, " %16s", buffer);
                if (f!=1) exit(1);

                if(strcmp(buffer, "_") == 0){
                    gate.params[gate.count] = -1;
                    gate.count++;
                } else {
                    int index = findParamIndex(buffer);
                    gate.params[gate.count] = index;
                    gate.count++;
                }
            }

        }

        //n inputs and 2^n outputs
        if (gate.op == DECODER){

            int n = 0;
            f = fscanf(file, "%d", &n);
            gate.size = n;

            //read n inputs
            for (int i = 0; i<n; i++){
                f= fscanf(file, " %16s", buffer);
                if (f!=1) exit(1);
                int index = findParamIndex(buffer);
                gate.params[gate.count] = index;
                gate.count++;
                
            }

            //read 2^n outputs
            for (int i = 0; i<(1<<n); i++){
                f= fscanf(file, " %16s", buffer);
                if (f!=1) exit(1);
                
                if(strcmp(buffer, "_") == 0){
                    gate.params[gate.count] = -1;
                    gate.count++;
                } else {
                    int index = findParamIndex(buffer);
                    gate.params[gate.count] = index;
                    gate.count++;
                }
            }
            

        }

        //n selectors, 2^n inputs, one output 
        if (gate.op == MULTIPLEXER){

            int n = 0;
            f = fscanf(file, "%d", &n);
            gate.size = n;

            //read 2^n inputs
            for (int i = 0; i<(1<<n); i++){
                f= fscanf(file, " %16s", buffer);
                if (f!=1) exit(1);

                int index = findParamIndex(buffer);
                gate.params[gate.count] = index;
                gate.count++;
            }

            //read n selector bits
            for (int i = 0; i<n; i++){
                f= fscanf(file, " %16s", buffer);
                if (f!=1) exit(1);

                int index = findParamIndex(buffer);
                gate.params[gate.count] = index;
                gate.count++;
            }

	    //read final output
	    f = fscanf(file, " %16s", buffer);
	    if (f!=1) exit(1);

	    int index = findParamIndex(buffer);
	    gate.params[gate.count] = index;
	    gate.count++;
        }

        //add gate to the linked list
        insertGate(gate);
    }

    //compute the circuit
    computeCircuit();

    //circuit is done, cleanup
    fclose(file);
    freeList();
    return 0;
}

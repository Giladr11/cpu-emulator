#include <stdio.h>
#include <stdbool.h>
#include "include/register_file.h"
#include "include/system.h"

bool load_program(system_t *system, const char *filename)
{
    FILE *file = fopen(filename, "rb");

    if (!file)
        return false;

    size_t bytes_read = fread(system->ram, 1, RAM_SIZE, file);

    if (ferror(file)) {
        fclose(file);
        return false;
    }

    int extra = fgetc(file);

    if (extra != EOF || ferror(file)) {
        fclose(file);
        return false;
    }

    fclose(file);

    if (bytes_read == 0)
        return false;

    system->cpu->registers[REG_PC] = 0;

    return true;
}

int main(int argc, char* argv)
{
    return 0;
}
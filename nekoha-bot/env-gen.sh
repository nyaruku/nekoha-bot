#!/bin/bash

# Example Env.h generator
sed 's/".*"/""/' src/Env.h > src/Env.h.example
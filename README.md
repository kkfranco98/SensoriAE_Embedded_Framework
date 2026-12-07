# SensoriAE Embedded Framework

SensoriAE is a C++ framework for organizing sensor acquisition pipelines in
embedded firmware. It provides objects you can instantiate and connect to form
graphs that define how sensor data moves through your application.

## Configuration

Copy [`extras/SensoriAE_user_configuration.h`](extras/SensoriAE_user_configuration.h)
to `include/SensoriAE_user_configuration.h` in your PlatformIO project.

Uncomment only the options your project needs. For each sensor you enable, add
its driver to `lib_deps`. If you don't need any optional settings, copy the file
as is.

## Project History

SensoriAE began in December 2024 as a local firmware experiment for a
development board I designed for a university course project. My initial goal
was to test the board. While working on its firmware, I started exploring how
to organize sensor acquisition by connecting reusable objects into graphs.

Those early experiments were not tracked in Git. I created the original
SensoriAE repository when I started developing the framework as a possible
thesis project. Its first commit is dated 30 August 2025, several months after
the initial experiment.

This repository continues that work from a cleaned-up snapshot of the original
project and is the official home for public releases of SensoriAE. The earlier
Git history remains in the original repository.
# CCSV

## What this library would like to be
A well documented, simple, header only CSV parser written in C without external dependences, and ready for most big data applications. 
This is a toy software, it should be simple and ready to use, without claiming to be super fast, but still be able to spit out fast data structures.

## Some comments
- For the moment the parser is single threaded.
- The error in CSVView is well rounded, covering both the reason for the error and also why it happened.
- The parse is divided into two different parsing rounds, the peak of memory allocated is abount double what is needed if mmap was used.
- CSVView is designed for read only, because the resulting buffer is a single string containing every usefull char of the csv file, 
allowing the software to call malloc three times only, one for cells, one for the provvisory buffer containining the whole file and one for the final buffer.

## Interface
- 

# Reflection By Roven Christian T. Almarines : Hashing and Program Integration

I focused on how the different parts of our project work together. The inventory array is good for showing and sorting items, and the hash table is good for finding items by ID. I learned that we have to keep both of them updated at the same time. If one has the new data and the other still has old data, then the program can give wrong results.

The collision examples helped me understand separate chaining better than the diagrams in class. Sometimes many IDs go into the same bucket, and the linked list lets us keep all of them without losing any. I also liked that the hash table's nodes are hidden inside its source file, so other modules only use its public functions. This showed me that good design is not just putting code in different files. It is also choosing what other parts of the program can and cannot see.

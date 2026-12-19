# Reflection By Traves Renz O. Luciano: Searching and Sorting

My main job in this project was learning how searching and sorting work in our inventory program. I found out that binary search is not just a faster version of linear search. It only works if the item IDs are already sorted. That is why our program keeps track of whether the inventory is sorted and picks the right search method.

Testing the sorting algorithms was really helpful because they did better or worse depending on the data. Insertion sort was good when the data was already sorted. Merge sort was slower sometimes but always steady. Quick sort was fast on most inputs, but it got slow when the data was already sorted because we picked the last item as the pivot. After seeing this, Big-O notation made more sense to me. I learned that you have to think about the input and not only the algorithm.

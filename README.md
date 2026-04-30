# Railway-Ticket-Booking-System-for-Coding-Skills-2(AP24110010967)-Project
Railway Ticket Booking System is a console‑based application developed in C++ that simulates a real‑world railway reservation platform. The project integrates multiple fundamental Data Structures and Algorithms to manage trains, passengers, bookings, cancellations, and waitlists efficiently.


#Key Data Structures Used:
Arrays & Strings – store train details (number, name, source, destination, timings) and generate alphanumeric PNRs.
Doubly Linked List – represent each coach’s seats, allowing quick allocation and deallocation.
Stack – enable undo of the last cancellation (admin feature).
Queue – implement a FIFO waitlist; when a seat frees up, the first waitlisted passenger gets confirmed.
Hash Tables (unordered_map / unordered_set) – provide O(1) lookups for PNR → booking details, user credentials, and track allocated seat numbers.
Greedy Algorithm (Activity Selection) – suggest the best non‑overlapping trains based on user’s preferred departure/arrival time window.
Dynamic Programming (Floyd‑Warshall) – compute the minimum fare for multi‑segment journeys (e.g., Delhi → Mumbai via Agra and Pune).


#Additional Features:
Role‑based access (Admin / User) with login and new user registration.
Admin can add/remove trains, view all bookings, and undo cancellations.
Users can book tickets, cancel their own bookings, view personal bookings, and check waitlists.
The system demonstrates how theoretical DSA concepts can be applied to solve a practical, real‑life problem in a clean and functional manner.


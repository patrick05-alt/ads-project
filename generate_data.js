const fs = require('fs');

const firstNames = ["James", "Emma", "Oliver", "Ava", "William", "Sophia", "Lucas", "Isabella", "Mason", "Mia"];
const lastNames = ["Smith", "Johnson", "Brown", "Taylor", "Anderson", "Thomas", "Jackson", "White", "Harris", "Martin"];
const roles = ["Developer", "Designer", "Manager", "Analyst", "Engineer", "Director"];
const cities = ["New York", "London", "Tokyo", "Paris", "Berlin", "Sydney"];

const generateRandomData = () => {
    const users = [];

    // Root-ish element
    users.push({
        id: 50,
        age: 35,
        salary: 120000,
        score: 95,
        name: "Root Admin",
        role: "System Administrator",
        city: "Seattle"
    });

    for (let i = 0; i < 24; i++) {
        const id = Math.floor(Math.random() * 99) + 1;
        const age = Math.floor(Math.random() * 45) + 20; // 20 to 65
        const salary = Math.floor(Math.random() * 80000) + 40000;
        const score = Math.floor(Math.random() * 100);
        
        const fname = firstNames[Math.floor(Math.random() * firstNames.length)];
        const lname = lastNames[Math.floor(Math.random() * lastNames.length)];
        const role = roles[Math.floor(Math.random() * roles.length)];
        const city = cities[Math.floor(Math.random() * cities.length)];

        users.push({
            id: id,
            age: age,
            salary: salary,
            score: score,
            name: `${fname} ${lname}`,
            role: role,
            city: city
        });
    }
    return users;
};

const data = generateRandomData();
fs.writeFileSync('data.json', JSON.stringify(data, null, 2));
console.log(`Generated data.json with ${data.length} records dynamically!`);

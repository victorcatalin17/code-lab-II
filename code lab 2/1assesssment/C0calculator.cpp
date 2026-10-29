#include<iostream>
#include<string>
using namespace std;

//Function to get the distance travelled by car
double getDistance(){
    double distance;
    cout << "Enter the distance travelled by the car (in miles): ";
    cin >> distance;
    return distance;
}

//Function to get the fuel type
string getFuelType(){
    string fuel;
    cout << "Enter fuel type(diesel or petrol): ";
    cin >> fuel;
    return fuel;
}

//Function to calculate C02 emissions
double calculateC02(double distance, string fuel){
    double consumtion=distance*9.66/100;
    double emission;
    if(fuel=="diesel"){
        emission=consumtion*2.68;
    }
    else if(fuel=="petrol"){
        emission=consumtion*2.31;
    }
    else{
        return -1;
    }
    return emission;        
}
int main(){
    double distance=getDistance();
    string fuel=getFuelType();

if(distance<0){
    cout<<"Distance cannot be negative"<<endl;
    return 0;
}
double result=calculateC02(distance,fuel);
if(result==-1){
    cout<<"Invalid fuel type"<<endl;
    return 0;
}
else{
    cout<<"The C02 emission is: "<<result<<" kg"<<endl;
}}
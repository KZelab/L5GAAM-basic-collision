#include <SFML/Graphics.hpp>
#include <SFML/system.hpp>
#include <cmath>

#include <algorithm>

#include <iostream>




namespace Physics
{
    struct Vec2 { float x, y; };


    struct box
    {
        float x, y; //start coords in the top left corner 
        float w, h; //width and height
    };

    struct disc
    {
        float x, y; // center position 
        float radius; 
    };

    struct plane
    {
        Vec2 p; //Point on the plane
        Vec2 n; // normalized normal vector
    };

    //create helpers
    float dot(Vec2 a, Vec2 b)
    {
        return (a.x * b.x) + (a.y * b.y);
    }

    float distSquared(Vec2 a, Vec2 b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        return (dx * dx) + (dy * dy);
    }

    //clamp constrains a value 'v' between the min and max
    float clamp(float v, float min, float max)
    {
        if (v < min) return min;
        if (v > max) return max; 
        return v;
    }


    //collision algorithms
    //AABB vs AABB (This algorithm is also known as "the separating axis theorem" 
    bool checkBoxBox(const box& a, const box& b)
    {
        //if there is a gap on any axis, there is no collision 
        bool gapX = (a.x + a.w < b.x) || (b.x + b.w < a.x);
        bool gapY = (a.y + a.h < b.y) || (b.y + b.h < a.y);

        return !(gapX || gapY);
    }

    //a disc vs disc
    bool checkDiscDisc(const disc& a, const disc& b)
    {
        float rSum = a.radius + b.radius;
        //compare the distance squared against the radius sum squared
        return distSquared({ a.x, a.y }, { b.x, b.y }) <= (rSum * rSum);
    }


    //a box vs a disc (The closest Point) algorithm
    bool checkBoxDisc(const box& b, const disc& d)
    {
        //phase 1, find the point on the box closest to the center of the disk 
        //clamp the disc center to the boxs min/max bounds 

        float closestX = clamp(d.x, b.x, b.x + b.w);
        float closestY = clamp(d.y, b.y, b.y + b.h);

        //phase 2, checks the distance from the closest point, to the disc center

        return distSquared({ closestX, closestY }, { d.x, d.y }) <= (d.radius * d.radius);
    }

    //the projected radius method (Box vs plane)
    bool checkBoxPlane(const box& b, const plane& plane)
    {
        //calculate half widths (extents)
        float eX = b.w / 2.f;
        float eY = b.h / 2.f;

        //calculate the box centers
        float cX = b.x + eX;
        float cY = b.y + eY;

        //project the box extents onto the plane normal to get the shadow length 
        //this tells us how far the box reaches along the normal direction

        float rProj = eX * std::abs(plane.n.x) + eY * std::abs(plane.n.y);

        //calculate the signed distance from the box center to the plane 
        Vec2 distanceToCenter = { cX - plane.p.x , cY - plane.p.y }; 

        float dist = dot(distanceToCenter, plane.n);

        //if the distance is within the projected radius, we intersect

        return std::abs(dist) <= rProj;
    }

    bool checkDiscPlane(const disc& d, const plane& plane)
    {
        //calculate the signed distance from the box center to the plane 
        Vec2 toCenter = { d.x - plane.p.x, d.y - plane.p.y };
        float dist = dot(toCenter, plane.n);

        return std::abs(dist) <= d.radius;

    }
}
int main()
{
    sf::RenderWindow window(sf::VideoMode({ 800,600 }), "collisions");

    window.setFramerateLimit(60);

    Physics::box staticBox = { 150.f, 150.f, 100.f, 100.f };
    Physics::disc staticDisc = { 400.f, 450.f, 50.f };

    //45 - degree wall plane
    Physics::plane wall = { {600.f, 300.f}, {-0.707f, -0.707f} };

    //visual counterparts
    sf::RectangleShape visBox({ staticBox.w, staticBox.h });
    visBox.setPosition({ staticBox.x, staticBox.y });
    visBox.setFillColor(sf::Color::Green);

    sf::CircleShape visDisc(staticDisc.radius);
    visDisc.setPosition({ staticDisc.x - staticDisc.radius, staticDisc.y - staticDisc.radius });
    visDisc.setFillColor(sf::Color::Blue);


    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>()) window.close();
        }



        sf::Vector2f mPos = static_cast<sf::Vector2f>(sf::Mouse::getPosition(window));

        Physics::box cursorBox = { mPos.x - 40.f, mPos.y - 40.f, 80.f, 80.f };
        Physics::disc cursorDisc = { mPos.x, mPos.y, 40.f };

        bool hitBox = false;
        bool hitDisc = false;
        bool hitPlane = false;

        if (false)
        {
            hitBox = Physics::checkBoxBox(staticBox, cursorBox);
            hitDisc = Physics::checkBoxDisc(cursorBox, staticDisc);
            hitPlane = Physics::checkBoxPlane(cursorBox, wall);
        }
        else
        {
            hitBox = Physics::checkBoxDisc(staticBox, cursorDisc);
            hitDisc = Physics::checkDiscDisc(cursorDisc, staticDisc);
            hitPlane = Physics::checkDiscPlane(cursorDisc, wall);
        }
 



        window.clear();//clr screen

        visBox.setFillColor(hitBox ? sf::Color::Magenta : sf::Color::Green);
        visDisc.setFillColor(hitDisc ? sf::Color::Magenta : sf::Color::Blue);

        window.draw(visBox);
        window.draw(visDisc);

        //draw the plane 
        sf::VertexArray line(sf::PrimitiveType::Lines, 2);
        line[0] = sf::Vertex({ 600.f + 200.f, 300.f - 200.f }, hitPlane ? sf::Color::Yellow : sf::Color::Red);
        line[1] = sf::Vertex({ 600.f - 200.f, 300.f + 200.f }, hitPlane ? sf::Color::Yellow : sf::Color::Red);
        window.draw(line);

        if (false)
        {
            sf::RectangleShape c({ cursorBox.w, cursorBox.h });
            c.setPosition({ cursorBox.x, cursorBox.y });
            c.setFillColor(sf::Color::Transparent);
            c.setOutlineColor(sf::Color::White);
            c.setOutlineThickness(2);
            window.draw(c);
        }
        else
        {
            sf::CircleShape c(cursorDisc.radius);
            c.setPosition({ cursorDisc.x - cursorDisc.radius, cursorDisc.y - cursorDisc.radius });
            c.setFillColor(sf::Color::Transparent);
            c.setOutlineColor(sf::Color::White);
            c.setOutlineThickness(2);
            window.draw(c);
        }


        window.display();
    }

}


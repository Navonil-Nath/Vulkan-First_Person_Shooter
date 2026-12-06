#include"camera.hpp"
#include<algorithm>
#include<cmath>

Camera::Camera(glm::vec3 cameraPosition):m_position(cameraPosition),groundEyeHeight(cameraPosition.y){};

glm::vec3 Camera::getFront(){
    glm::vec3 front{};
    front.x=std::cos(glm::radians(yaw))*std::cos(glm::radians(pitch));
    front.y=std::sin(glm::radians(pitch));
    front.z=std::sin(glm::radians(yaw))*std::cos(glm::radians(pitch));

    return glm::normalize(front);


}

glm::mat4 Camera::getViewMatrice(){
    glm::vec3 front= getFront();
    
    return glm::lookAt(m_position,m_position+front,globalUp);



}

glm::mat4 Camera::getProjectionMatrice(float aspectRatio){
    glm::mat4 proj = glm::perspective(glm::radians(fview),aspectRatio,nearPlane,farPlane);
    //now inthe vulkan coordinate system the y(+) is downwards
    //so we inverse the y coordinates
    proj[1][1]*=-1.0f;
    return proj;
    
}

void Camera::ProcessInput(GLFWwindow* window,float deltaTime){//takes the input from the user and updates the matrices accordinglly
   
    if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS){
        glfwSetWindowShouldClose(window,GLFW_TRUE);  //the window and application should close upon pressing esc
        return;
    }

    //check if the l is pressed
    bool lPressed=(glfwGetKey(window,GLFW_KEY_L)==GLFW_PRESS);
    if(lPressed){
        m_cursorMode=!m_cursorMode; //using nemonics to maintain cocnsistency acress frames
        //this shall chage the modes from cursor to free rotate everytime 'l ' is pressed
    }
    is_L_pressed=lPressed;
    if(m_cursorMode){
        glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_NORMAL);
        isFirstFrame=true; //this shall avoid abrut change of angles while swapping between cursor modes
        return;
    }

    
    //i will make the window go cursor free so that we can rotate around freelly 
    glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED); 
    
    double currentMouseX=0.0f;
    double currentMouseY=0.0f;
    //getting the current mouse coordinates
    glfwGetCursorPos(window,&currentMouseX,&currentMouseY);

    //checking if it is the first frame?
    if(isFirstFrame){
        last_mouse_posX=currentMouseX;
        last_mouse_posY=currentMouseY;
        isFirstFrame=false;
    }

    //after the first frame calculating the offsets of the cursor position to move the camera view
    float offsetX=static_cast<float>(currentMouseX-last_mouse_posX)*mouseSensitivity;
    float offsetY=static_cast<float>(last_mouse_posY-currentMouseY)*mouseSensitivity;

    //updating the last positions of the cursor for the next frame
    last_mouse_posX=currentMouseX;
    last_mouse_posY=currentMouseY;


    //based on the next new cursor position we need to calcuate the new yaw and pitch
    yaw+=offsetX;
    pitch=std::clamp(pitch+offsetY,-89.0f,89.0f); //clamping so that the camera stays within the limited +y -y rotation
    
    //now we need to get the front vector<ie  the vector along which the camera is currentlly looking>
    glm::vec3 front_vector=getFront();
    //now the front vector is in the 3d space but out camera moves along in the 2d space so for the translation part 
    //for this we will take the x and z component of the front vector while keeping the y component 0,0
    glm::vec3 flat_Vector=glm::normalize(glm::vec3(front_vector.x,0.0f,front_vector.z));
    //calculating the right vector from the global up vector and the right vector
    glm::vec3 right_vector=glm::normalize(glm::cross(flat_Vector,globalUp));


    bool shouldSprint=(glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS) || glfwGetKey(window,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS;
    float speed=shouldSprint?sprintSpeed:movementSpeed;
    float sync_speed=speed*deltaTime;
    
    if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)m_position+=flat_Vector*sync_speed; 
    if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)m_position-=flat_Vector*sync_speed; 
    if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)m_position+=right_vector*sync_speed; 
    if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)m_position-=right_vector*sync_speed; 

    //--------adding the move up pressing e functionality
    if(glfwGetKey(window,GLFW_KEY_E)==GLFW_PRESS)m_position+=globalUp*sync_speed;
    if(glfwGetKey(window,GLFW_KEY_Z)==GLFW_PRESS)m_position-=globalUp*sync_speed;    
  
    //jump
    if(glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS && isGrounded){
        verticalVelocity=jumpVelocity;

        isGrounded=false; //for the next frame as well
 
        
        
        /** 
        //now since the space is presse and the position is updated we need to check if the position passed the celling height
        if(m_position.y>=maxCellingHeight){
            m_position.y=maxCellingHeight;
            isGrounded=false;
        }
        if(isGrounded==false){
            m_position.y+=verticalVelocity*deltaTime;
            if(m_position.y<=groundEyeHeight){
                m_position.y=groundEyeHeight;
                //sset the vertical velocity to be 0 for the next frame
                verticalVelocity=0.0f;
                isGrounded=true;

            }
        } */      
    } //if space pressed

    if(isGrounded==false){
        m_position.y+=verticalVelocity*deltaTime;
        verticalVelocity-=gravity*deltaTime; //for the next frame when the space is released;
      
        
    

        if(m_position.y>=maxCellingHeight){
            m_position.y=maxCellingHeight;

        }
        if(m_position.y<groundEyeHeight){
            m_position.y=groundEyeHeight;
            isGrounded=true;
        }
              
    }


    
    /**   ----------------------------old Code---------------------------------------------------
    glm::vec3 Front_Vector=getFront();
    glm::vec3 right=glm::normalize(glm::cross(Front_Vector,globalUp)); //cross producr of the front vector and the globalUp vector
    //not that here the globalUp is the unoversal vector always pointiing to the +y axis
    float movementSpeed_mycomp=movementSpeed*deltaTime;  //this ensures that equal distance is covered in equal time in the game coordinates irrespective of the frame rates
    
    //getting the keyboard input from the user
    if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)m_position+=Front_Vector*movementSpeed_mycomp; 
    if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)m_position-=Front_Vector*movementSpeed_mycomp; 
    if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)m_position+=right*movementSpeed_mycomp; 
    if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)m_position-=right*movementSpeed_mycomp; 
    if(glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS)m_position+=globalUp*movementSpeed_mycomp; 
    if(glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS)m_position-=globalUp*movementSpeed_mycomp;   


    //for now i will implement a system where we click the rightMouse button to look around<will update it to seemless clickless view around later>
    if(glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS){
        //make the cursor disabled in this stare
        glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);

        double currentMouseX=0.0f;
        double currentMouseY=0.0f;
        //get the current mouse coordinates
        glfwGetCursorPos(window,&currentMouseX,&currentMouseY);

        if(isFirstFrame){
            last_mouse_posX=currentMouseX;
            last_mouse_posY=currentMouseY;
            isFirstFrame=false;
        }
        //we need to multiply the offsetX and offsetY by the mouseSensitivity beacuse the glfw measure displacements in pixels and ours camera class records distances and displacements in degrees
        //say if the offsetY displacement is 10 pixels then 0.1*10 ensures that only 10 degrees is moved along the y axis etc.. a greater value of mouseSensitivity means a greater displacement
        float offsetX=static_cast<float>(currentMouseX-last_mouse_posX)*mouseSensitivity;
        float offsetY=static_cast<float>(last_mouse_posY-currentMouseY)*mouseSensitivity;

        last_mouse_posX=currentMouseX;  //for the next frame
        last_mouse_posY=currentMouseY;  // ..

        //update the camera rotation/position along the x and y axis
        //x axis
        yaw+=offsetX;
        pitch=std::clamp(pitch+offsetY,-89.0f,89.0f); //here i am clipping the maximum view in the upwards(89.0f) and the maximum downward view/rotation (-89.0f);
    

    }
    else{
        //if the right button is not clicked
        glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_NORMAL);   
        isFirstFrame=true; 
    }
    ---------------------------------------------------------------------------------------------**/
}

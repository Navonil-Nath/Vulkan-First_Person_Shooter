#include"modelLoader.hpp"
#include<cstring>
#include<vector>

namespace{
    //local use functions------
    std::string extractfilename(const std::string& filePath){
        std::filesystem::path  fullPath(filePath);

        //obtaining the file name with extension
        std::string outPut=fullPath.filename().string();
        return outPut;
    }

    //texture loading function

    std::unique_ptr<Texture_Image> uploadPixels(VkDevice device,VkPhysicalDevice physical_device,CommandBuffer& handle,VkQueue queue,CreateImage& uploader,VkFormat format,uint32_t width,uint32_t height,void* pixels){

        StaggingBuffer buffer(device,physical_device,pixels,static_cast<VkDeviceSize>(width*height*4));
        std::unique_ptr<Texture_Image> texture=std::make_unique<Texture_Image>(device,physical_device,width,height,format);
        uploader.UploadFromBuffer(texture->get_image(),handle,queue,buffer.getBuffer(),*texture);

        return texture;

    }

    glm::mat4 getNodeTransformMat(const tinygltf::Node& node){
        //it is usually a 4* 4 matrix
        if(node.matrix.size()==16){
            return glm::make_mat4(node.matrix.data());  //glm::mat4 stores float values , but the tinygltf stores 16 doubles,glm::make_mat4() converts the 16 doubles to glm::float
        }
        else { //their is no  4*4 matrix and we need to make a 4x4 matrix out of the translation vector,quaternion vector and the rotation vector
            
            glm::mat4 new_mat{1.0f};
            //translation vector is usually 3x3
            if(node.translation.size()==3){
                new_mat=glm::translate(new_mat,glm::vec3(node.translation[0],node.translation[1],node.translation[2]));
            }
            if(node.rotation.size()==4){
                glm::quat q(static_cast<float>(node.rotation[3]),static_cast<float>(node.rotation[0]),static_cast<float>(node.rotation[1]),static_cast<float>(node.rotation[2])); //this creates a vec4 of the quaternion 
                //next we need to add this quaternion to the mat4
                new_mat*=glm::mat4_cast(q);                                

            }
            if(node.scale.size()==3){

                new_mat=glm::scale(new_mat,glm::vec3(node.scale[0],node.scale[1],node.scale[2]));
            }

            return new_mat;
        }
    }

    const unsigned char* getByte(const tinygltf::Model& model,int accessorId,size_t default_stride,size_t& outstride){
        const tinygltf::Accessor& acc=model.accessors[accessorId];
        const tinygltf::BufferView& bufferview=model.bufferViews[acc.bufferView];
        const tinygltf::Buffer& buffer=model.buffers[bufferview.buffer];

        /*
        now we need to check in what arrangement the bytes are arrainged in the buffer. ie whether they are in the 
        [pos][pos][pos]............[nor][nor][nor]...
        or in the [pos,nor,tex,index][pos,nor,tex,index],........
        in the first case the acc.byteStride[bufferview] value will be  0 but in the second case it will be valid value   
        
        */

        int countStride=acc.ByteStride(bufferview);

        if(countStride>0){
            outstride=static_cast<size_t>(countStride);
        }
        else{
            outstride=default_stride; //which is the size_t glm::vec3
        }
        //now returning the pointer to the start of the byte of the particular buffer view in the buffer ->it could be to the position,normal or uv etc etc
        return buffer.data.data()+bufferview.byteOffset + acc.byteOffset;

        //buffer.data.data() brings the pointer to the starting byte of the buffer->scene.bin
        //bufferview.byteOffset brings the pointer to the spevific byte within the whole buffer.data which is the mesh of our choice
        //acc,byteOffset brings the pointer to the specific pos or normal or texuv etc etc buffer data of the whole mesh with in that bufferview


    }

    //now we will extract all the vertice data of a particular mesh

    std::vector<Vertex> get_Vertices_Of_a_Mesh(const tinygltf::Model& model,const tinygltf::Primitive& Mesh){
        size_t pos_stride=0;
        size_t norm_stride=0;
        size_t uv_stride=0;

        const unsigned char* pos_ptr=nullptr;  //this pointer  will point to the first byte of the vertice positions buffer containing all the positions  of the current mesh
        const unsigned char* norm_ptr=nullptr; //this pointer will point to the first byte of of the normal buffer from the model->buffer[] containing all the normals per vertice of the current mesh
        const unsigned char* texture_ptr=nullptr; //this will point to the first byte of the texture.....


        std::vector<Vertex> mesh_vertices;

        size_t totalVerticesMesh;

        int positionId=Mesh.attributes.at("POSITION");
        totalVerticesMesh=model.accessors[positionId].count; //resize the vector to the no fo vertices present in the mesh
        if(Mesh.attributes.count("POSITION")){ //it checks whether the position attribute contains the location of the acccessor object in the model -->0 if yes else 1 or -1
            pos_ptr=getByte(model,positionId,sizeof(glm::vec3),pos_stride); //this if clause is to avoid error if a particularmesh doesn't have the position attribute
        }
        


       
        if(Mesh.attributes.count("NORMAL")){
            int normId=Mesh.attributes.at("NORMAL");
            norm_ptr=getByte(model,normId,sizeof(glm::vec3),norm_stride); // //this if clause is to avoid error if a particularmesh doesn't have the "NORMAL" attribute
        }
        

        
        if(Mesh.attributes.count("TEXCOORD_0")){
            int textureId=Mesh.attributes.at("TEXCOORD_0");
            texture_ptr=getByte(model,textureId,sizeof(glm::vec2),uv_stride);// this if clause is to avoid error if a particularmesh doesn't have the "TEXTURE" attribute
        }
        

        mesh_vertices.resize(totalVerticesMesh);

        for(size_t i=0;i<mesh_vertices.size();++i){
            if(pos_ptr){
                mesh_vertices[i].position= *reinterpret_cast<const glm::vec3*>(pos_ptr+i*pos_stride); //the pos_ptr points to an buffer/array of bytes and the 
            //mesh_vertices.position or mesh_vertices.normal or mesh_vertices.texture
            //shall only store the numeric int/float values  so we need to convert them andget the actual data only using the 
            //converion  *reinterpret_cast<const glm::vec3*>
            }

            if(norm_ptr){
                mesh_vertices[i].normal= *reinterpret_cast<const glm::vec3*>(norm_ptr+i*norm_stride);
            }
            
            if(texture_ptr){
                mesh_vertices[i].uv= *reinterpret_cast<const glm::vec2*>(texture_ptr+i* uv_stride);
            }
            

            mesh_vertices[i].texture_index=0.0f; //no need we will get it from the descriptor set in the shader file

        }

        return mesh_vertices;
    
    }

    //now we need to get the indices of the vertices from the tinygltf::porimitive for particular meshes

    std::vector<uint32_t>get_Indices_of_a_Mesh(const tinygltf::Model& model,const tinygltf::Primitive& Mesh,std::vector<Vertex>& vertices){ //passing the vertices by reference avoids copying all the thoudands of vertices as we just need to check the size
        size_t vertexCount=vertices.size();

        std::vector<uint32_t> mesh_indices;

        if(Mesh.indices<0){ //in case their is no indices for the particular mesh
            mesh_indices.resize(vertexCount);
            for(uint32_t i=0;i<vertexCount;++i){
                mesh_indices[i]=i;
            }
            return mesh_indices; //let's hope this case doesn't come
        }        
        //else
        size_t indices_stride=0;
        //now getting where in the model->accessor the indices for a mesh is stored
        const auto& id=Mesh.indices;
        // then getting the accessor object to that id of that particular mesh
        const tinygltf::Accessor& accId_object = model.accessors[id]; //this holds all the info regarding the offset and the type of the indices in the indices buffer
        //now getting the pointer to that first byte of the indices buffer
        const unsigned char* indices_ptr=getByte(model,id,0,indices_stride);

        mesh_indices.resize(accId_object.count); //resixing the final vector to the no of indices in the  indices bufer of this mesh
        for(uint32_t i=0;i<accId_object.count;++i){
            if(accId_object.componentType==TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT){
                mesh_indices[i]= reinterpret_cast<const uint32_t*>(indices_ptr)[i];

            }
            else if(accId_object.componentType==TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT){
                mesh_indices[i]=reinterpret_cast<const uint16_t*>(indices_ptr)[i]; //unsigned short is 16 bits

            }
            else{
                mesh_indices[i]=indices_ptr[i];
            }
        }

        return mesh_indices;
    }    

    //function to return the image view of a particular mesh's texture from the m_model_textures
    VkImageView getMeshTexture(const int texId,tinygltf::Model& model,const std::vector<std::unique_ptr<Texture_Image>>&all_textures,VkImageView fallback){
        if(texId>=0 && texId<static_cast<int>(model.textures.size())){
            int imageId=model.textures[texId].source;
            if(imageId>=0 && imageId<static_cast<int>(all_textures.size())){
                return all_textures[imageId]->get_image_view();
            }         
        }

        //return the white texture
        return fallback;
    }




}//namespace

GltfModel::~GltfModel()=default;

void GltfModel::LoadFallbackTextures(CommandBuffer& cmdHandle,VkQueue queue,CreateImage& image_creator){
    //R8G8B8A8 reads four bytes per component but glm::vec3 is 16 bytes per component
    //unsigned holds values from the 1.0 to 255
    unsigned char fallbackTexture[4]={255, 255, 255, 255}; //1x1 texture  pure white texture
    unsigned char fallbackNormal[4]={128, 128, 255, 255} ; //should face the camera  +z vulkan coordinate

    m_model_white_albedo_texture=uploadPixels(m_device,m_physicalDevice,cmdHandle,queue,image_creator,VK_FORMAT_R8G8B8A8_SRGB,1,1,&fallbackTexture);
    m_model_normal_texture=uploadPixels(m_device,m_physicalDevice,cmdHandle,queue,image_creator,VK_FORMAT_R8G8B8A8_UNORM,1,1,&fallbackNormal);



}

GltfModel::GltfModel(VkDevice device,VkPhysicalDevice physicalDevice,const std::string& filePath,CommandBuffer& cmdHandle,VkQueue queue,VkDescriptorPool setpool,VkDescriptorSetLayout descriptor_layout,VkSampler sampler):m_device(device),m_physicalDevice(physicalDevice),m_sampler(sampler){
    model = std::make_unique<tinygltf::Model>();
    loader=std::make_unique<tinygltf::TinyGLTF>();
    CreateImage image_creator;
    //we need to account for the both gltf and the glb models
    std::string file=extractfilename(filePath);
    //get it extension
    std::filesystem::path Extension(file);
    if(Extension.extension()==".glb"){
        loaded=loader->LoadBinaryFromFile(model.get(),&err,&warn,filePath);    
    }
    else if(Extension.extension()==".gltf"){
        loaded=loader->LoadASCIIFromFile(model.get(),&err,&warn,filePath);
    }
    else{
        throw std::runtime_error("An invalid file type is submitted");
    }

    if(loaded==false){
        throw std::runtime_error("the tinyglf models coudn't be loaded");
    }
    std::cout<<"[GLTF_Model] loaded is "<<file<<"total no of meshes in the model is "<<model->meshes.size()<<" total no of textures in the model loaded is "<<model->images.size()<<std::endl;


    std::vector<bool> isImagePresent(model->images.size()); //this is a look table to keep account of all the availabale images to the meshes
    
    //loading the default white textures
    LoadFallbackTextures(cmdHandle,queue,image_creator);
    
    for(const auto& mat: model->materials){
        //obtaining the index of the texture struct from the images[] array
        int texId=mat.pbrMetallicRoughness.baseColorTexture.index;
        
        if(texId>=0 && texId<static_cast<int>(model->textures.size())){ //beacuse indices start with 0
            //obtain the index of the texture for the model->texture
            int imageId=model->textures[texId].source;
            if(imageId>=0 && imageId<static_cast<int>(model->images.size())){
                isImagePresent[imageId]=true; //this ensures that only those ids are involved to be true where model->image->texture ispresent
            }

        }
    }

    for(size_t i=0;i<model->images.size();++i){
        auto& img=model->images[i];    //this ensures we take images  of images[] which had data
        
        VkFormat format=isImagePresent[i]?VK_FORMAT_R8G8B8A8_SRGB:VK_FORMAT_R8G8B8A8_UNORM;

        if(img.component==4){
            m_model_textures.push_back(uploadPixels(m_device,m_physicalDevice,cmdHandle,queue,image_creator,format,img.width,img.height,img.image.data()));
        }
        else if(img.component==3){   //optional part
            //we need to convert them to 4 format
            std::vector<unsigned char> rgba(static_cast<size_t>(img.width) * img.height * 4, 255);
            for (size_t p = 0; p < static_cast<size_t>(img.width) * img.height; ++p) {
                rgba[p * 4 + 0] = img.image[p * 3 + 0];
                rgba[p * 4 + 1] = img.image[p * 3 + 1];
                rgba[p * 4 + 2] = img.image[p * 3 + 2];
            }
            m_model_textures.push_back(uploadPixels(m_device, m_physicalDevice, cmdHandle, queue, image_creator,format,img.width,img.height,rgba.data()));
        }

        else{
            throw std::runtime_error("invalid image type");
        }        

    }

    //extract the primitives per node
    int sceneId=model->defaultScene>=0?model->defaultScene:0;
    for(int rootNode:model->scenes[sceneId].nodes){
        ProcessNode(rootNode,m_sampler,descriptor_layout,setpool,glm::mat4{1.0f});
    }  



}

void GltfModel::Draw(VkCommandBuffer& cmdBuffer,VkPipelineLayout pipelineLayout,glm::mat4 worldMatrix){

    //---very importent to note----------------------------------


    //this Draw() function doesn't draw the entire kodel at a time  it draws the model slowlly one mesh at a time



    for(GltfPrimitive& primitive: all_model_meshes){
        //this will loop through all the meshes of the model and draw them one by one to the gpu world with accuate positioning with the help of 
        //the worldMatrix
        VkDescriptorSet set=primitive.model_textures_set->get();
        vkCmdBindDescriptorSets(cmdBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,pipelineLayout,3,1,&set,0,nullptr);

        PushConstantObject pc{};
        pc.model= worldMatrix*primitive.local_node_transform;
        pc.baseColorFactor=primitive.baseColorFactor;
        pc.metallicFactor=primitive.metallicFactor;
        pc.roughnessFactor=primitive.roughnessFactor;

        vkCmdPushConstants(cmdBuffer,pipelineLayout,VK_SHADER_STAGE_VERTEX_BIT| VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(PushConstantObject),&pc);

        //the graphics pipeline will be binded in the distinct RecordCOmmandBuffer() function for each of the model seperatelly in the app.cpp

        VkBuffer vertexBuffer[]={primitive.mesh_vertices->getVertexBuffer()};

        VkDeviceSize offsets[]={0};

        vkCmdBindVertexBuffers(cmdBuffer,0,1,vertexBuffer,offsets);
        vkCmdBindIndexBuffer(cmdBuffer,primitive.mesh_indices->getIndexBuffer(),0,VK_INDEX_TYPE_UINT32);

        vkCmdDrawIndexed(cmdBuffer,primitive.mesh_indices->getIndex_Count(),1,0,0,0);

    }
}

void GltfModel::ProcessNode(int nodeId,VkSampler sampler,VkDescriptorSetLayout set_layout,VkDescriptorPool set_pool,glm::mat4 worldmatrix){ //runs per node to extact the gltf-Primitive struct of each node and all it's contents
    tinygltf::Node& node= model->nodes[nodeId];

    glm::mat4 matrix=worldmatrix*getNodeTransformMat(node);

    if(node.mesh>=0){
        for(tinygltf::Primitive& primitive:model->meshes[node.mesh].primitives){
            //security measure if a position attribute is missing from the primitive continue to the next mesh
            if(!primitive.attributes.count("POSITION")){
                continue;
            }   
            
            //extrating the vertices of the mesh
            std::vector<Vertex>vertices=get_Vertices_Of_a_Mesh(*model,primitive);
            //extracting the indices of a mesh
            std::vector<uint32_t>indices=get_Indices_of_a_Mesh(*model,primitive,vertices);

            GltfPrimitive to_fill_primitive{};

            to_fill_primitive.local_node_transform=matrix;
            to_fill_primitive.mesh_vertices=std::make_unique<VertexBuffer>(m_physicalDevice,m_device,vertices);
            to_fill_primitive.mesh_indices=std::make_unique<IndexBuffer>(m_device,m_physicalDevice,indices);

            to_fill_primitive.model_textures_set=std::make_unique<DescriptorSet>(m_device,set_layout,set_pool);
                //putting in the default white textures-------------------
            VkImageView albedo_Image_view=m_model_white_albedo_texture->get_image_view();
            VkImageView normal_image_view=m_model_normal_texture->get_image_view();;
            VkImageView metallic_image_view=m_model_white_albedo_texture->get_image_view();

            if(primitive.material >=0){
                tinygltf::Material& material=model->materials[primitive.material];
                if(material.pbrMetallicRoughness.baseColorFactor.size()==4){
                    const auto& color=material.pbrMetallicRoughness.baseColorFactor;
                    to_fill_primitive.baseColorFactor=glm::vec4(color[0],color[1],color[2],color[3]);
                    //acquiring the model's metallic nature and roughness factor-->they decide how stronglly the surface/texture reflects light
                    to_fill_primitive.metallicFactor=static_cast<float>(material.pbrMetallicRoughness.metallicFactor);
                    to_fill_primitive.roughnessFactor=static_cast<float>(material.pbrMetallicRoughness.roughnessFactor);


                }
                albedo_Image_view=getMeshTexture(material.pbrMetallicRoughness.baseColorTexture.index,*model,m_model_textures,albedo_Image_view);
                normal_image_view=getMeshTexture(material.normalTexture.index,*model,m_model_textures,normal_image_view);
                metallic_image_view=getMeshTexture(material.pbrMetallicRoughness.metallicRoughnessTexture.index,*model,m_model_textures,metallic_image_view);

            }   

            //now need to create the descriptors 
            gltf_texture_descriptor.CreateNormalDescriptor(m_device,to_fill_primitive.model_textures_set->get(),albedo_Image_view,normal_image_view,metallic_image_view,sampler);

            //now we had filled all the attributes of this primitive so we will push it to the all_model_meshes

            all_model_meshes.push_back(std::move(to_fill_primitive)); //as the to_fill_primitive is a std::unique_ptr




        }//primitive

    }//node
            //now to run the same process for all the child nodes of this node
    for(int child_node:node.children){
        ProcessNode(child_node,sampler,set_layout,set_pool,matrix);
    }

}

